/*************************************************************************************************
 * Archivo:       GPIO.c
 * Descripción:   Implementación de subrutinas de inicialización de puertos e interrupciones
 * externas para manejar alertas de Bluetooth, control del Servo y retroalimentación visual.
 *************************************************************************************************/
#include "GPIO.h"    // Incluye las definiciones y prototipos del módulo GPIO
#include "SYSTICK.h" // Incluye prototipos para el uso de retardos por hardware
#include "I2C.h"     // Incluye prototipos para el control del estado y pantalla OLED
#include "UART.h"    // Incluye prototipos para enviar mensajes de alerta por Bluetooth
#include "PWM.h"     // Incluye prototipos para el control de apertura/cierre del servomotor

extern volatile uint8_t estado_sistema; // Importa la variable global que define el estado de la cerradura
extern char hora_actual_global[10];     // Importa el buffer global que almacena la hora del RTC

// --- REGISTROS DE RELOJES DEL SISTEMA ---
#define SYSCTL_RCGCGPIO_R   (*((volatile uint32_t *)0x400FE608)) // Registro para habilitar el reloj de los puertos GPIO
#define SYSCTL_PRGPIO_R     (*((volatile uint32_t *)0x400FEA08)) // Registro para verificar que el reloj de los puertos esté listo

// --- REGISTROS DEL CONTROLADOR DE INTERRUPCIONES (NVIC) ---
#define NVIC_EN1_R          (*((volatile uint32_t *)0xE000E104)) // Registro para habilitar interrupciones 32 a 63
#define NVIC_EN2_R          (*((volatile uint32_t *)0xE000E108)) // Registro para habilitar interrupciones 64 a 95
#define NVIC_PRI13_R        (*((volatile uint32_t *)0xE000E434)) // Registro para configurar prioridades de interrupciones 52 a 55
#define NVIC_PRI18_R        (*((volatile uint32_t *)0xE000E448)) // Registro para configurar prioridades de interrupciones 72 a 75
#define NVIC_UNPEND1_R      (*((volatile uint32_t *)0xE000E284)) // Registro para limpiar interrupciones pendientes (32 a 63)
#define NVIC_UNPEND2_R      (*((volatile uint32_t *)0xE000E288)) // Registro para limpiar interrupciones pendientes (64 a 95)

// --- REGISTROS GPIO PUERTOS F y N (Leds de usuario) ---
#define GPIO_PORTF_DIR_R    (*((volatile uint32_t *)0x4005D400)) // Dirección de datos del Puerto F
#define GPIO_PORTF_DEN_R    (*((volatile uint32_t *)0x4005D51C)) // Habilitación digital del Puerto F
#define GPIO_PORTN_DIR_R    (*((volatile uint32_t *)0x40064400)) // Dirección de datos del Puerto N
#define GPIO_PORTN_DEN_R    (*((volatile uint32_t *)0x4006451C)) // Habilitación digital del Puerto N

// --- REGISTROS GPIO PUERTO K (Botón Intruso) ---
#define GPIO_PORTK_DATA_R   (*((volatile uint32_t *)0x400613FC)) // Registro de datos del Puerto K
#define GPIO_PORTK_DIR_R    (*((volatile uint32_t *)0x40061400)) // Dirección de datos del Puerto K
#define GPIO_PORTK_DEN_R    (*((volatile uint32_t *)0x4006151C)) // Habilitación digital del Puerto K
#define GPIO_PORTK_PUR_R    (*((volatile uint32_t *)0x40061510)) // Resistencias Pull-Up del Puerto K
#define GPIO_PORTK_IS_R     (*((volatile uint32_t *)0x40061404)) // Configuración de sensibilidad (flanco o nivel) del Puerto K
#define GPIO_PORTK_IBE_R    (*((volatile uint32_t *)0x40061408)) // Configuración de detección de ambos flancos del Puerto K
#define GPIO_PORTK_IEV_R    (*((volatile uint32_t *)0x4006140C)) // Configuración de flanco (subida o bajada) del Puerto K
#define GPIO_PORTK_IM_R     (*((volatile uint32_t *)0x40061410)) // Máscara de interrupción del Puerto K (habilitación local)
#define GPIO_PORTK_ICR_R    (*((volatile uint32_t *)0x4006141C)) // Limpieza de bandera de interrupción del Puerto K

// --- REGISTROS GPIO PUERTO L (Botón Abierto) ---
#define GPIO_PORTL_DATA_R   (*((volatile uint32_t *)0x400623FC)) // Registro de datos del Puerto L
#define GPIO_PORTL_DIR_R    (*((volatile uint32_t *)0x40062400)) // Dirección de datos del Puerto L
#define GPIO_PORTL_DEN_R    (*((volatile uint32_t *)0x4006251C)) // Habilitación digital del Puerto L
#define GPIO_PORTL_PUR_R    (*((volatile uint32_t *)0x40062510)) // Resistencias Pull-Up del Puerto L
#define GPIO_PORTL_IS_R     (*((volatile uint32_t *)0x40062404)) // Configuración de sensibilidad del Puerto L
#define GPIO_PORTL_IBE_R    (*((volatile uint32_t *)0x40062408)) // Configuración de detección de ambos flancos del Puerto L
#define GPIO_PORTL_IEV_R    (*((volatile uint32_t *)0x4006240C)) // Configuración de flanco del Puerto L
#define GPIO_PORTL_IM_R     (*((volatile uint32_t *)0x40062410)) // Máscara de interrupción del Puerto L
#define GPIO_PORTL_ICR_R    (*((volatile uint32_t *)0x4006241C)) // Limpieza de bandera de interrupción del Puerto L

// --- REGISTROS GPIO PUERTO M (Botón Cerrado) ---
#define GPIO_PORTM_DATA_R   (*((volatile uint32_t *)0x400633FC)) // Registro de datos del Puerto M
#define GPIO_PORTM_DIR_R    (*((volatile uint32_t *)0x40063400)) // Dirección de datos del Puerto M
#define GPIO_PORTM_DEN_R    (*((volatile uint32_t *)0x4006351C)) // Habilitación digital del Puerto M
#define GPIO_PORTM_PUR_R    (*((volatile uint32_t *)0x40063510)) // Resistencias Pull-Up del Puerto M
#define GPIO_PORTM_IS_R     (*((volatile uint32_t *)0x40063404)) // Configuración de sensibilidad del Puerto M
#define GPIO_PORTM_IBE_R    (*((volatile uint32_t *)0x40063408)) // Configuración de detección de ambos flancos del Puerto M
#define GPIO_PORTM_IEV_R    (*((volatile uint32_t *)0x4006340C)) // Configuración de flanco del Puerto M
#define GPIO_PORTM_IM_R     (*((volatile uint32_t *)0x40063410)) // Máscara de interrupción del Puerto M
#define GPIO_PORTM_ICR_R    (*((volatile uint32_t *)0x4006341C)) // Limpieza de bandera de interrupción del Puerto M

void Configurar_Puertos(void) {
    SYSCTL_RCGCGPIO_R |= 0x1E20;                                // Habilita reloj para puertos: N (Bit 12), M (Bit 11), L (Bit 10), K (Bit 9) y F (Bit 5)
    while((SYSCTL_PRGPIO_R & 0x1E20) != 0x1E20){};              // Espera hasta que los módulos GPIO F, K, L, M, N estén listos

    // Configuración Leds (Salidas)
    GPIO_PORTN_DIR_R |= 0x03; GPIO_PORTN_DEN_R |= 0x03;         // Pines PN0 y PN1 como salidas digitales (Leds integrados D1 y D2)
    GPIO_PORTF_DIR_R |= 0x11; GPIO_PORTF_DEN_R |= 0x11;         // Pines PF0 y PF4 como salidas digitales (Leds integrados D3 y D4)

    // Configuración Botones (Entradas con Pull-Up)
    GPIO_PORTK_DIR_R &= ~0x01; GPIO_PORTK_DEN_R |= 0x01; GPIO_PORTK_PUR_R |= 0x01; // Pin PK0 como entrada digital con resistencia pull-up
    GPIO_PORTM_DIR_R &= ~0x01; GPIO_PORTM_DEN_R |= 0x01; GPIO_PORTM_PUR_R |= 0x01; // Pin PM0 como entrada digital con resistencia pull-up
    GPIO_PORTL_DIR_R &= ~0x01; GPIO_PORTL_DEN_R |= 0x01; GPIO_PORTL_PUR_R |= 0x01; // Pin PL0 como entrada digital con resistencia pull-up
}

void Configurar_Interrupciones(void) {
    // Configuración del tipo de detección (Flanco de bajada)
    GPIO_PORTK_IS_R &= ~0x01; GPIO_PORTK_IBE_R &= ~0x01; GPIO_PORTK_IEV_R &= ~0x01; // PK0: Sensible a flanco (IS=0), un solo flanco (IBE=0), de bajada (IEV=0)
    GPIO_PORTM_IS_R &= ~0x01; GPIO_PORTM_IBE_R &= ~0x01; GPIO_PORTM_IEV_R &= ~0x01; // PM0: Sensible a flanco (IS=0), un solo flanco (IBE=0), de bajada (IEV=0)
    GPIO_PORTL_IS_R &= ~0x01; GPIO_PORTL_IBE_R &= ~0x01; GPIO_PORTL_IEV_R &= ~0x01; // PL0: Sensible a flanco (IS=0), un solo flanco (IBE=0), de bajada (IEV=0)

    // Limpieza de banderas y habilitación local
    GPIO_PORTK_ICR_R = 0x01; GPIO_PORTM_ICR_R = 0x01; GPIO_PORTL_ICR_R = 0x01;      // Limpia cualquier interrupción residual previa en PK0, PM0 y PL0
    GPIO_PORTK_IM_R |= 0x01; GPIO_PORTM_IM_R |= 0x01; GPIO_PORTL_IM_R |= 0x01;      // Desenmascara (habilita) la interrupción local en los pines PK0, PM0 y PL0

    // Configuración de prioridades en el NVIC
    NVIC_PRI13_R = (NVIC_PRI13_R & 0xFFFFFF1F) | (0x00 << 5);   // Asigna Prioridad 0 a la Interrupción 52 (Puerto K)
    NVIC_PRI13_R = (NVIC_PRI13_R & 0xFFFF1FFF) | (0x05 << 13);  // Asigna Prioridad 5 a la Interrupción 53 (Puerto L)
    NVIC_PRI18_R = (NVIC_PRI18_R & 0xFFFFFF1F) | (0x03 << 5);   // Asigna Prioridad 3 a la Interrupción 72 (Puerto M)

    // Habilitación global en el NVIC
    NVIC_EN1_R |= (1 << 20);                                    // Habilita la Interrupción 52 (Puerto K) en el registro EN1 (Bit 20)
    NVIC_EN1_R |= (1 << 21);                                    // Habilita la Interrupción 53 (Puerto L) en el registro EN1 (Bit 21)
    NVIC_EN2_R |= (1 << 8);                                     // Habilita la Interrupción 72 (Puerto M) en el registro EN2 (Bit 8)
}

// --- MANEJADOR DE INTERRUPCIÓN: INTRUSO (Puerto K) ---
void GPIOPortK_Handler(void) {
    estado_sistema = ESTADO_INTRUSO;                            // Actualiza la máquina de estados global a "Intruso"
    PWM_Cerrar();                                               // Ejecuta la subrutina para asegurar el cierre mecánico del servomotor

    UART6_WriteString("[");                                     // Inicia el marco de la estampa de tiempo
    UART6_WriteString(hora_actual_global);                      // Imprime la hora actual extraída del buffer del RTC
    UART6_WriteString("] ¡ALERTA: INTRUSO DETECTADO!\r\n");       // Envía el mensaje de alerta vía Bluetooth

    uint8_t i; SysTick_Wait10ms();                              // Retardo mínimo para estabilizar el microcontrolador ante el rebote
    uint32_t respaldo_N = GPIO_PORTN_DATA_R; uint32_t respaldo_F = GPIO_PORTF_DATA_R; // Respalda el estado actual de los LEDs
    GPIO_PORTN_DATA_R &= ~0x03; GPIO_PORTF_DATA_R &= ~0x11;     // Apaga todos los LEDs de usuario para iniciar el parpadeo

    for(i = 0; i < 3; i++) {                                    // Bucle de parpadeo de advertencia (LEDs rojos encendidos)
        GPIO_PORTN_DATA_R |= 0x02; GPIO_PORTF_DATA_R |= 0x01;   // Enciende D2 (PN1) y D3 (PF0) - Indicación de alerta
        Delay_ms(250);                                          // Retardo bloqueante de 250ms
        GPIO_PORTN_DATA_R &= ~0x02; GPIO_PORTF_DATA_R &= ~0x01; // Apaga los LEDs de advertencia
        Delay_ms(250);                                          // Retardo bloqueante de 250ms
    }
    GPIO_PORTN_DATA_R = respaldo_N; GPIO_PORTF_DATA_R = respaldo_F; // Restaura los LEDs a su estado previo al evento
    GPIO_PORTK_ICR_R = 0x01;                                    // Limpia la bandera de interrupción local del pin PK0
    i = GPIO_PORTK_ICR_R;                                       // Lectura ficticia para forzar la escritura al registro (pipeline flush)
    NVIC_UNPEND1_R = (1 << 20);                                 // Limpia cualquier interrupción colgada en el NVIC correspondiente al Puerto K
}

// --- MANEJADOR DE INTERRUPCIÓN: CIERRE (Puerto M) ---
void GPIOPortM_Handler(void) {
    estado_sistema = ESTADO_CERRADO;                            // Actualiza la máquina de estados global a "Cerrado"
    PWM_Cerrar();                                               // Manda el pulso PWM correspondiente a 0 grados al servomotor

    UART6_WriteString("["); UART6_WriteString(hora_actual_global); // Genera estampa de tiempo
    UART6_WriteString("] INFO: El sistema ha sido CERRADO.\r\n");  // Notifica del evento vía UART/Bluetooth

    uint8_t i; SysTick_Wait10ms();                              // Anti-rebote por software
    uint32_t respaldo_N = GPIO_PORTN_DATA_R; uint32_t respaldo_F = GPIO_PORTF_DATA_R; // Guarda estado previo de los LEDs
    GPIO_PORTN_DATA_R &= ~0x03; GPIO_PORTF_DATA_R &= ~0x11;     // Apaga todos los LEDs

    for(i = 0; i < 5; i++) {                                    // Bucle de parpadeo de estado (LEDs de estado cerrados)
        GPIO_PORTF_DATA_R |= 0x11;                              // Enciende D3 (PF0) y D4 (PF4)
        Delay_ms(250);                                          // Espera 250 milisegundos
        GPIO_PORTF_DATA_R &= ~0x11;                             // Apaga los LEDs
        Delay_ms(250);                                          // Espera 250 milisegundos
    }
    GPIO_PORTN_DATA_R = respaldo_N; GPIO_PORTF_DATA_R = respaldo_F; // Restaura la configuración visual
    GPIO_PORTM_ICR_R = 0x01;                                    // Limpia la bandera de interrupción en el hardware de PM0
    i = GPIO_PORTM_ICR_R;                                       // Fuerza la actualización del bus de memoria
    NVIC_UNPEND2_R = (1 << 8);                                  // Limpia la interrupción en cola en el NVIC para el Puerto M
}

// --- MANEJADOR DE INTERRUPCIÓN: APERTURA (Puerto L) ---
void GPIOPortL_Handler(void) {
    estado_sistema = ESTADO_ABIERTO;                            // Actualiza la máquina de estados global a "Abierto"
    PWM_Abrir();                                                // Manda el pulso PWM para girar el servomotor 180 grados

    UART6_WriteString("["); UART6_WriteString(hora_actual_global); // Genera estampa de tiempo
    UART6_WriteString("] INFO: Puerta ABIERTA manualmente.\r\n");  // Envía registro del evento por comunicación serial

    uint8_t i; SysTick_Wait10ms();                              // Anti-rebote rudimentario por retardo
    uint32_t respaldo_N = GPIO_PORTN_DATA_R; uint32_t respaldo_F = GPIO_PORTF_DATA_R; // Almacena estado visual actual
    GPIO_PORTN_DATA_R &= ~0x03; GPIO_PORTF_DATA_R &= ~0x11;     // Limpia las salidas de los LEDs

    for(i = 0; i < 8; i++) {                                    // Bucle de parpadeo rápido (LEDs de estado abierto)
        GPIO_PORTN_DATA_R |= 0x03;                              // Enciende D1 (PN0) y D2 (PN1)
        Delay_ms(250);                                          // Mantiene encendido 250ms
        GPIO_PORTN_DATA_R &= ~0x03;                             // Apaga los LEDs
        Delay_ms(250);                                          // Mantiene apagado 250ms
    }
    GPIO_PORTN_DATA_R = respaldo_N; GPIO_PORTF_DATA_R = respaldo_F; // Devuelve los LEDs al estado original
    GPIO_PORTL_ICR_R = 0x01;                                    // Reinicia la bandera de solicitud de interrupción local del PL0
    i = GPIO_PORTL_ICR_R;                                       // Forzado de sincronización de bus
    NVIC_UNPEND1_R = (1 << 21);                                 // Indica al NVIC que la atención a la interrupción del Puerto L concluyó
}
