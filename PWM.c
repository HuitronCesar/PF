/*************************************************************************************************
 * Archivo:       PWM.c
 * Descripción:   Configuración e implementación del módulo PWM0. Se utiliza el Generador 2
 * para emitir señales PWM en el pin PG0 (PWM4) destinadas a un servomotor SG90.
 *************************************************************************************************/
#include "PWM.h" // Incluye las definiciones y prototipos relacionados con el PWM

// --- REGISTROS DE RELOJES Y CONTROL DEL SISTEMA ---
#define SYSCTL_RCGCPWM_R    (*((volatile uint32_t *)0x400FE640)) // Registro para proveer reloj a los módulos PWM
#define SYSCTL_RCGCGPIO_R   (*((volatile uint32_t *)0x400FE608)) // Registro para proveer reloj a los puertos GPIO
#define SYSCTL_PRPWM_R      (*((volatile uint32_t *)0x400FEA40)) // Registro para comprobar la estabilización del reloj PWM
#define SYSCTL_PRGPIO_R     (*((volatile uint32_t *)0x400FEA08)) // Registro para comprobar la estabilización del reloj GPIO

// --- REGISTROS DEL PUERTO G (Base 0x4005E000) ---
#define GPIO_PORTG_DIR_R    (*((volatile uint32_t *)0x4005E400)) // Registro de dirección de datos del Puerto G
#define GPIO_PORTG_AFSEL_R  (*((volatile uint32_t *)0x4005E420)) // Registro de selección de función alterna del Puerto G
#define GPIO_PORTG_DEN_R    (*((volatile uint32_t *)0x4005E51C)) // Registro de habilitación digital del Puerto G
#define GPIO_PORTG_PCTL_R   (*((volatile uint32_t *)0x4005E52C)) // Registro de control de puertos (mapeo de funciones alternas)

// --- REGISTROS DEL MÓDULO PWM0 ---
#define PWM0_CC_R           (*((volatile uint32_t *)0x40028FC8)) // Registro de configuración de reloj global para el módulo PWM0
#define PWM0_ENABLE_R       (*((volatile uint32_t *)0x40028008)) // Registro maestro para habilitar/deshabilitar salidas PWM

// --- REGISTROS DEL GENERADOR 2 (La señal PWM4 es controlada por el Generador 2) ---
#define PWM0_2_CTL_R        (*((volatile uint32_t *)0x400280C0)) // Registro de control principal del Generador 2
#define PWM0_2_LOAD_R       (*((volatile uint32_t *)0x400280D0)) // Registro de recarga (define el periodo total de la señal)
#define PWM0_2_CMPA_R       (*((volatile uint32_t *)0x400280D8)) // Registro comparador A (define el ciclo de trabajo de la señal PWM4)
#define PWM0_2_GENA_R       (*((volatile uint32_t *)0x400280E0)) // Registro de control de acciones para la salida A (PWM4)

void PWM_Init(void) {
    // 1. Habilitación de relojes base
    SYSCTL_RCGCPWM_R |= 0x01;                                           // Habilita el reloj de la placa madre dirigido al módulo PWM0 (Bit 0)
    SYSCTL_RCGCGPIO_R |= 0x40;                                          // Habilita el reloj de la placa madre dirigido al Puerto G (Bit 6)

    // 2. Espera de estabilización
    while((SYSCTL_PRPWM_R & 0x01) == 0){};                              // Retiene el programa hasta que el módulo PWM0 confirme estar activo
    while((SYSCTL_PRGPIO_R & 0x40) == 0){};                             // Retiene el programa hasta que el Puerto G confirme estar activo

    // 3. Configuración del pin físico PG0
    GPIO_PORTG_AFSEL_R |= 0x01;                                         // Activa el modo de función alterna para el pin PG0 (Bit 0)
    GPIO_PORTG_PCTL_R = (GPIO_PORTG_PCTL_R & 0xFFFFFFF0) | 0x00000006;  // Limpia los 4 bits del PG0 y le asigna el valor 6 (Mapeo a PWM4)
    GPIO_PORTG_DEN_R |= 0x01;                                           // Activa las capacidades de electrónica digital en el pin PG0
    GPIO_PORTG_DIR_R |= 0x01;                                           // Configura expresamente el pin PG0 como salida física

    // 4. Configuración del reloj interno del PWM
    // A 16MHz, un divisor de 64 genera 250,000 ticks por segundo. Cada tick = 4 microsegundos.
    PWM0_CC_R = 0x0107;                                                 // Bit 8=1 (Usar divisor), Bits 2:0=111 (Divisor /64)

    // 5. Preparación del Generador 2
    PWM0_2_CTL_R = 0;                                                   // Detiene temporalmente las operaciones del Generador 2 para configurar parámetros

    // 6. Configuración de comportamiento de la señal (Action)
    PWM0_2_GENA_R = 0x0000008C;                                         // Instruye al generador a poner la salida en ALTO al recargar (LOAD) y en BAJO al alcanzar CMPA

    // 7. Configuración del periodo (Frecuencia)
    // Para 50Hz (20ms), se requieren 5000 ticks a 250kHz. El registro LOAD requiere n-1.
    PWM0_2_LOAD_R = 4999;                                               // Fija el contador máximo para establecer un periodo exacto de 20ms

    // 8. Configuración del pulso inicial (Posición cerrada)
    // Un ancho de pulso de 1ms requiere 250 ticks. El comparador A se activa en: LOAD - 250.
    PWM0_2_CMPA_R = 4749;                                               // Fija el ciclo de trabajo inicial en 1 milisegundo (Servomotor a 0 grados)

    // 9. Arranque del sistema
    PWM0_2_CTL_R |= 0x01;                                               // Reactiva el Generador 2 en modo de conteo descendente
    PWM0_ENABLE_R |= 0x10;                                              // Habilita la ruta final de la señal desde el Generador 2 hacia el pin de salida PWM4 (Bit 4)
}

void PWM_Abrir(void) {
    // Para abrir el servomotor a 180°, se necesita un pulso aproximado de 2ms.
    // 2ms = 500 ticks. Se resta este valor a LOAD (4999 - 500).
    PWM0_2_CMPA_R = 4499;                                               // Actualiza el comparador en caliente para ampliar el ciclo de trabajo
}

void PWM_Cerrar(void) {
    // Para cerrar el servomotor a 0°, se necesita regresar al pulso de 1ms.
    // 1ms = 250 ticks. Se resta este valor a LOAD (4999 - 250).
    PWM0_2_CMPA_R = 4749;                                               // Actualiza el comparador en caliente para reducir el ciclo de trabajo
}
