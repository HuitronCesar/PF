/*************************************************************************************************
 * Universidad Nacional Autónoma de México (UNAM)
 * Facultad de Ingeniería | Departamento de Electrónica
 *
 * Asignatura:    Microprocesadores y Microcontroladores
 * Profesor:      M.I. Christo Aldair Lara Tenorio
 * Alumno:        César Ernesto Huitrón De la Vega
 * Fecha:         2 de junio de 2026
 *
 * Proyecto:      Proyecto Final
 * Descripción:   Rutina principal del sistema de control de acceso. Integra los módulos I2C,
 * UART, ADC, PWM y GPIO para gestionar una cerradura electrónica interactiva.
 *************************************************************************************************/
#include <stdint.h>  // Incluye las definiciones de tipos de enteros de tamaño fijo estándar
#include "GPIO.h"    // Prototipos para el control de botones, LEDs e interrupciones externas
#include "SYSTICK.h" // Prototipos para la generación de retardos bloqueantes por hardware
#include "I2C.h"     // Prototipos para el control de la pantalla OLED y lectura del RTC DS3231
#include "ADC.h"     // Prototipos para la adquisición analógica de los ejes del Joystick
#include "UART.h"    // Prototipos para la transmisión y recepción serial vía Bluetooth HC-05
#include "PWM.h"     // Prototipos para la generación de señales de control del servomotor SG90

// --- VARIABLES GLOBALES DEL SISTEMA ---
volatile uint8_t clave_ingresada[4] = {0, 0, 0, 0}; // Arreglo que almacena los 4 dígitos introducidos por el usuario
volatile uint8_t cursor_actual = 0;                 // Índice que rastrea qué dígito de la contraseña se está modificando (0 a 3)
volatile uint8_t estado_sistema = ESTADO_CERRADO;   // Máquina de estados principal, inicia con el sistema bloqueado

char hora_actual_global[10] = "--:--:--";           // Buffer de caracteres para almacenar la estampa de tiempo extraída del RTC
const uint8_t PASSWORD_CORRECTA[4] = {1, 2, 3, 4};  // Definición constante de la clave de acceso autorizada almacenada en Flash

int main(void) {
    Delay_ms(250);                                  // Retardo inicial para permitir la estabilización de los rieles de voltaje físicos

    // --- 1. INICIALIZACIÓN DE HARDWARE Y PERIFÉRICOS ---
    Configurar_Puertos();                           // Activa y direcciona los puertos F, K, L, M y N para LEDs y botonera
    Joystick_Init();                                // Configura el ADC0 (Secuenciador 2) para leer los canales AIN0 y AIN1
    UART6_Init();                                   // Arranca el módulo serial a 9600 baudios para enlace con módulo Bluetooth
    PWM_Init();                                     // Inicializa el Generador 2 del PWM0 y establece el servomotor a 0 grados

    I2C0_Init();                                    // Habilita el bus I2C0 a 100kbps (Pines PB2 y PB3)
    OLED_Init();                                    // Envía la secuencia de comandos de configuración a la pantalla SSD1315
    OLED_LimpiarPantalla();                         // Borra cualquier dato residual en la RAM gráfica del display

    // --- 2. ACTIVACIÓN DEL CONTROL DE EVENTOS ---
    Configurar_Interrupciones();                    // Configura el NVIC y los puertos para responder a los botones físicos (K, L, M)

    // --- VARIABLES LOCALES DEL SUPER-BUCLE ---
    uint32_t valores_joystick[2];                   // Arreglo para almacenar la conversión cruda (0-4095) de los ejes X e Y
    uint8_t contador_leds = 0;                      // Variable de estado para la secuencia visual binaria de los LEDs de usuario
    uint32_t temporizador_ciclos = 0;               // Contador de iteraciones para crear retardos asíncronos en la secuencia de LEDs

    // --- 3. SUPER-BUCLE PRINCIPAL (Super Loop) ---
    while(1) {
        // --- 3.1 Actualización de Tiempo Real ---
        I2C0_ObtenerHora(hora_actual_global);       // Solicita al esclavo I2C (DS3231) la hora actual y actualiza el buffer global

        // --- 3.2 Lectura Analógica del Joystick ---
        Joystick_Read_XY(valores_joystick);         // Dispara el ADC por software y recupera el par de coordenadas
        uint32_t eje_x = valores_joystick[0];       // Extrae el valor crudo de 12 bits correspondiente al Eje X (Izquierda/Derecha)
        uint32_t eje_y = valores_joystick[1];       // Extrae el valor crudo de 12 bits correspondiente al Eje Y (Arriba/Abajo)

        // --- 3.3 Lógica de Interfaz de Usuario: Modificación de Valor (Eje Y) ---
        if (eje_y < 500) {                          // Evalúa si la palanca se desplazó físicamente hacia arriba (Voltaje cercano a GND)
            // Incrementa el dígito actual y aplica módulo 10 para regresar a 0 si supera 9
            clave_ingresada[cursor_actual] = (clave_ingresada[cursor_actual] + 1) % 10;
            Delay_ms(250);                          // Retardo anti-repetición para evitar desplazamientos múltiples incontrolados
        } else if (eje_y > 3500) {                  // Evalúa si la palanca se desplazó físicamente hacia abajo (Voltaje cercano a 3.3V)
            if (clave_ingresada[cursor_actual] == 0) clave_ingresada[cursor_actual] = 9; // Lógica de desbordamiento inverso (0 -> 9)
            else clave_ingresada[cursor_actual]--;  // Decrementa el valor numérico del dígito actual
            Delay_ms(250);                          // Retardo anti-repetición para el usuario
        }

        // --- 3.4 Lógica de Interfaz de Usuario: Navegación del Cursor (Eje X) ---
        if (eje_x > 3500) {                         // Evalúa si la palanca se desplazó a la derecha
            cursor_actual = (cursor_actual + 1) % 4; // Desplaza el cursor y aplica módulo 4 para retornar al inicio al superar el final
            Delay_ms(250);                          // Retardo anti-repetición horizontal
        } else if (eje_x < 500) {                   // Evalúa si la palanca se desplazó a la izquierda
            if (cursor_actual == 0) cursor_actual = 3; // Lógica de desbordamiento horizontal (Posición 0 salta a la Posición 3)
            else cursor_actual--;                   // Retrocede el índice de edición
            Delay_ms(250);                          // Retardo anti-repetición horizontal
        }

        // --- 3.5 Evaluación de Contraseña (Botón del Joystick) ---
        if (Joystick_Boton_Presionado()) {          // Verifica el estado del pin PE4 mediante el módulo ADC/GPIO
            // Compara celda por celda el buffer del usuario contra el arreglo constante autorizado
            if (clave_ingresada[0] == PASSWORD_CORRECTA[0] &&
                clave_ingresada[1] == PASSWORD_CORRECTA[1] &&
                clave_ingresada[2] == PASSWORD_CORRECTA[2] &&
                clave_ingresada[3] == PASSWORD_CORRECTA[3]) {

                estado_sistema = ESTADO_ABIERTO;    // Modifica la variable global para cambiar la máquina de estados a Apertura
                PWM_Abrir();                        // Llama a la subrutina que ajusta el ciclo de trabajo del PWM a ~2ms (180 grados)

                UART6_WriteString("[");                                 // Genera inicio de formato de log
                UART6_WriteString(hora_actual_global);                  // Inserta la estampa de tiempo actual
                UART6_WriteString("] INFO: Puerta ABIERTA (Password OK)\r\n"); // Transmite evento de éxito por UART/Bluetooth

                // Limpieza del buffer de ingreso por motivos de seguridad (Wipe)
                clave_ingresada[0] = 0; clave_ingresada[1] = 0;
                clave_ingresada[2] = 0; clave_ingresada[3] = 0;
                cursor_actual = 0;                  // Reinicia el puntero gráfico al primer dígito

            } else {                                // Caso contrario: Se introdujo una combinación errónea
                estado_sistema = ESTADO_INTRUSO;    // Escala la máquina de estados a nivel de Alerta
                PWM_Cerrar();                       // Llama a la subrutina que ajusta el ciclo de trabajo a ~1ms (0 grados) por seguridad

                UART6_WriteString("[");                                 // Genera inicio de formato de log
                UART6_WriteString(hora_actual_global);                  // Inserta la estampa de tiempo actual
                UART6_WriteString("] ¡ALERTA: Password INCORRECTO!\r\n"); // Notifica del intento fallido al administrador remoto

                // Limpieza del buffer para forzar al usuario a empezar de nuevo
                clave_ingresada[0] = 0; clave_ingresada[1] = 0;
                clave_ingresada[2] = 0; clave_ingresada[3] = 0;
                cursor_actual = 0;                  // Regresa el cursor al inicio
            }
            Delay_ms(500);                          // Retardo largo post-evaluación para dar retroalimentación clara al usuario
        }

        // --- 3.6 Evaluación de Comandos Remotos (Bluetooth HC-05) ---
        if(UART6_Available()) {                     // Consulta la bandera RXFE del hardware UART6 para saber si hay bytes en la FIFO
            char comando = UART6_ReadChar();        // Extrae el carácter de la capa física del registro de datos

            if (comando == 'A' || comando == 'a') { // Verifica si el carácter ASCII corresponde a la instrucción de Apertura
                estado_sistema = ESTADO_ABIERTO;    // Modifica el estado lógico general a Abierto
                PWM_Abrir();                        // Enlaza la instrucción remota con la acción mecánica del servomotor

                UART6_WriteString("["); UART6_WriteString(hora_actual_global); // Envía respuesta con estampa de tiempo
                UART6_WriteString("] Comando BT: Puerta Abierta\r\n");         // Confirma la ejecución remota de la instrucción

                // Resetea la interfaz local de contraseña por consistencia del sistema
                clave_ingresada[0] = 0; clave_ingresada[1] = 0;
                clave_ingresada[2] = 0; clave_ingresada[3] = 0;
                cursor_actual = 0;

            } else if (comando == 'C' || comando == 'c') { // Verifica si el carácter corresponde a la instrucción de Cierre
                estado_sistema = ESTADO_CERRADO;    // Modifica el estado lógico general a Cerrado
                PWM_Cerrar();                       // Reajusta el comparador del Generador 2 del PWM a la posición segura

                UART6_WriteString("["); UART6_WriteString(hora_actual_global); // Responde con estampa de tiempo
                UART6_WriteString("] Comando BT: Puerta Cerrada\r\n");         // Confirma bloqueo remoto exitoso

                // Resetea la interfaz local para dejarla en estado virgen
                clave_ingresada[0] = 0; clave_ingresada[1] = 0;
                clave_ingresada[2] = 0; clave_ingresada[3] = 0;
                cursor_actual = 0;
            }
        }

        // --- 3.7 Actualización de Retroalimentación Visual en Display ---
        OLED_MostrarContrasena(clave_ingresada, cursor_actual); // Sobrescribe la matriz I2C con los dígitos y la posición actual de edición
        OLED_MostrarEstado(estado_sistema);                     // Imprime en la parte baja la cadena correspondiente a la variable de estado global

        // --- 3.8 Secuencia Multiplexada de LEDs (Indicador visual dinámico del ciclo principal) ---
        temporizador_ciclos++;                      // Aumenta el registro contador de iteraciones para crear un divisor de frecuencia por software
        if(temporizador_ciclos > 3) {               // Cada 4 iteraciones del while, se ejecuta el cambio de estado LED
            temporizador_ciclos = 0;                // Reinicia el contador de software
            GPIO_PORTN_DATA_R &= ~0x03; GPIO_PORTF_DATA_R &= ~0x11; // Apaga los 4 LEDs simultáneamente mediante una limpieza de bits

            // Convierte el valor decimal de 'contador_leds' en sus 4 bits binarios y los enruta a los pines físicos dispersos
            if(contador_leds & 0x01) GPIO_PORTN_DATA_R |= 0x02; // Bit 0 -> Controla LED D2 (PN1)
            if(contador_leds & 0x02) GPIO_PORTN_DATA_R |= 0x01; // Bit 1 -> Controla LED D1 (PN0)
            if(contador_leds & 0x04) GPIO_PORTF_DATA_R |= 0x10; // Bit 2 -> Controla LED D4 (PF4)
            if(contador_leds & 0x08) GPIO_PORTF_DATA_R |= 0x01; // Bit 3 -> Controla LED D3 (PF0)

            contador_leds++;                        // Incrementa el valor para el próximo ciclo
            if(contador_leds > 15) contador_leds = 0; // Desborda a 0 si supera 1111 en binario (15)
        }

        Delay_ms(20);                               // Retardo de finalización de ciclo (Loop delay) para no saturar al procesador
    }
}
