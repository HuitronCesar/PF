/*************************************************************************************************
 * Archivo:       UART.h
 * Descripción:   Prototipos de funciones para la inicialización y uso de la comunicación serial.
 * Configurado específicamente para el módulo UART6 (Puerto P) y el Bluetooth.
 *************************************************************************************************/
#ifndef UART_H // Comienza la protección contra la inclusión múltiple de este archivo
#define UART_H // Define el símbolo UART_H para registrar que el archivo ya se leyó

#include <stdint.h> // Proporciona las definiciones para variables enteras de tamaño exacto

// --- Prototipos de funciones para la comunicación serial mediante UART6 ---
void UART6_Init(void);                   // Configura los relojes, la velocidad en baudios y funciones alternas de los pines UART6
void UART6_WriteChar(char data);         // Envía un único carácter (1 byte) al buffer de transmisión serial
void UART6_WriteString(const char *str); // Recorre y transmite una cadena de caracteres completa hasta encontrar el terminador nulo ('\0')
char UART6_ReadChar(void);               // Retiene el flujo del programa hasta recibir un carácter por el puerto y lo devuelve
uint8_t UART6_Available(void);           // Revisa la bandera de estado de recepción para indicar si existen datos en cola por leer

#endif /* UART_H */ // Cierre de la condición de preprocesador para la cabecera de UART
