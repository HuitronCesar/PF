/*************************************************************************************************
 * Archivo:       UART.c
 * Descripción:   Implementación de subrutinas para inicializar y controlar la comunicación
 * serial a través del módulo UART6 (Puerto P), utilizado para el Bluetooth HC-05.
 *************************************************************************************************/
#include "UART.h" // Incluye las definiciones y prototipos específicos de la comunicación UART

// --- REGISTROS DE RELOJES DEL SISTEMA ---
#define SYSCTL_RCGCUART_R   (*((volatile uint32_t *)0x400FE618)) // Registro para habilitar el reloj de los módulos UART
#define SYSCTL_RCGCGPIO_R   (*((volatile uint32_t *)0x400FE608)) // Registro para habilitar el reloj de los puertos GPIO
#define SYSCTL_PRUART_R     (*((volatile uint32_t *)0x400FEA18)) // Registro para verificar que el reloj del UART esté listo
#define SYSCTL_PRGPIO_R     (*((volatile uint32_t *)0x400FEA08)) // Registro para verificar que el reloj del GPIO esté listo

// --- REGISTROS GPIO PUERTO P (Base 0x40065000) ---
#define GPIO_PORTP_DIR_R    (*((volatile uint32_t *)0x40065400)) // Registro para configurar la dirección (entrada/salida) de los pines
#define GPIO_PORTP_AFSEL_R  (*((volatile uint32_t *)0x40065420)) // Registro para habilitar funciones alternas en los pines
#define GPIO_PORTP_DEN_R    (*((volatile uint32_t *)0x4006551C)) // Registro para habilitar la función digital de los pines
#define GPIO_PORTP_PCTL_R   (*((volatile uint32_t *)0x4006552C)) // Registro para seleccionar la función alterna específica (multiplexor)

// --- REGISTROS UART6 (Base 0x40012000) ---
#define UART6_DR_R          (*((volatile uint32_t *)0x40012000)) // Registro de datos del UART (lectura/escritura de caracteres)
#define UART6_FR_R          (*((volatile uint32_t *)0x40012018)) // Registro de banderas (estado de transmisión/recepción)
#define UART6_IBRD_R        (*((volatile uint32_t *)0x40012024)) // Registro para la parte entera del divisor de baudios
#define UART6_FBRD_R        (*((volatile uint32_t *)0x40012028)) // Registro para la parte fraccionaria del divisor de baudios
#define UART6_LCRH_R        (*((volatile uint32_t *)0x4001202C)) // Registro de control de línea (longitud de palabra, paridad, bits de parada)
#define UART6_CTL_R         (*((volatile uint32_t *)0x40012030)) // Registro de control principal del módulo UART
#define UART6_CC_R          (*((volatile uint32_t *)0x40012FC8)) // Registro de configuración del reloj para el UART

void UART6_Init(void) {
    SYSCTL_RCGCUART_R |= 0x40;                                          // Habilita el reloj específico para el módulo UART6 (Bit 6)
    SYSCTL_RCGCGPIO_R |= 0x2000;                                        // Habilita el reloj específico para el Puerto P (Bit 13)

    while((SYSCTL_PRUART_R & 0x40) == 0){};                             // Espera bloqueante hasta que el módulo UART6 reporte estar listo
    while((SYSCTL_PRGPIO_R & 0x2000) == 0){};                           // Espera bloqueante hasta que el Puerto P reporte estar listo

    UART6_CTL_R &= ~0x01;                                               // Deshabilita el módulo UART6 (limpiando el bit UARTEN) antes de configurarlo

    // Cálculo del Baud Rate: BRD = 16,000,000 / (16 * 9600) = 104.1666667
    UART6_IBRD_R = 104;                                                 // Asigna la parte entera del cálculo de baudios (104)
    UART6_FBRD_R = 11;                                                  // Asigna la parte fraccionaria del cálculo (0.1666667 * 64 + 0.5 = 11)

    UART6_LCRH_R = 0x60;                                                // Configura la línea: longitud de palabra de 8 bits, sin paridad, 1 bit de parada (WLEN=3)
    UART6_CC_R = 0x00;                                                  // Configura el UART para utilizar el reloj principal del sistema

    GPIO_PORTP_AFSEL_R |= 0x03;                                         // Habilita la función alterna en los pines PP0 (Rx) y PP1 (Tx)
    GPIO_PORTP_PCTL_R = (GPIO_PORTP_PCTL_R & 0xFFFFFF00) | 0x00000011;  // Asigna la función alterna 1 (UART) específicamente a PP0 y PP1
    GPIO_PORTP_DEN_R |= 0x03;                                           // Habilita los pines PP0 y PP1 para operar como señales digitales

    UART6_CTL_R |= 0x301;                                               // Habilita el UART6 (Bit 0), la transmisión (Bit 8) y la recepción (Bit 9)
}

void UART6_WriteChar(char data) {
    while((UART6_FR_R & 0x20) != 0);                                    // Espera en un bucle vacío si la bandera TXFF (Transmitter FIFO Full) está en 1
    UART6_DR_R = data;                                                  // Escribe el carácter en el registro de datos para enviarlo al buffer
}

void UART6_WriteString(const char *str) {
    while(*str) {                                                       // Itera mientras el carácter al que apunta str no sea el terminador nulo ('\0')
        UART6_WriteChar(*str);                                          // Envía el carácter actual llamando a la función de transmisión individual
        str++;                                                          // Incrementa el puntero para pasar al siguiente carácter de la cadena
    }
}

uint8_t UART6_Available(void) {
    if((UART6_FR_R & 0x10) == 0) {                                      // Verifica si la bandera RXFE (Receiver FIFO Empty) está en 0 (hay datos)
        return 1;                                                       // Retorna 1 indicando que existe al menos un carácter listo para leer
    }
    return 0;                                                           // Retorna 0 indicando que el buffer de recepción está vacío
}

char UART6_ReadChar(void) {
    while((UART6_FR_R & 0x10) != 0);                                    // Espera en un bucle vacío mientras la bandera RXFE esté en 1 (Buffer vacío)
    return (char)(UART6_DR_R & 0xFF);                                   // Lee el registro de datos, aplica una máscara de 8 bits y lo retorna como carácter
}
