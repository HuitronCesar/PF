/*************************************************************************************************
 * Archivo:       ADC.h
 * Descripción:   Definición de prototipos de funciones para el módulo ADC0, utilizado
 * para la lectura analógica del Joystick y su botón digital integrado.
 *************************************************************************************************/
#ifndef ADC_H // Evita que este encabezado sea incluido y compilado más de una vez
#define ADC_H // Define el identificador único de este archivo de cabecera

#include <stdint.h> // Incluye los tipos de datos estándar del lenguaje C

// --- Prototipos de funciones para el manejo del módulo ADC y el Joystick ---
void Joystick_Init(void);                   // Configura el reloj del ADC0, los secuenciadores y el pin digital para el botón
void Joystick_Read_XY(uint32_t *xy_values); // Dispara una conversión ADC y almacena los valores de X e Y en un arreglo de punteros
uint8_t Joystick_Boton_Presionado(void);    // Lee el pin digital del botón del Joystick y retorna un indicador lógico de estado

#endif /* ADC_H */ // Fin de la directiva de protección contra múltiples inclusiones
