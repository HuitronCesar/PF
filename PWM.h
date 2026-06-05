/*************************************************************************************************
 * Archivo:       PWM.h
 * Descripción:   Prototipos de funciones y configuraciones para el módulo de Modulación por
 * Ancho de Pulso (PWM), orientado al control físico del servomotor SG90.
 *************************************************************************************************/
#ifndef PWM_H // Directiva para prevenir que este archivo sea evaluado múltiples veces
#define PWM_H // Definición del identificador de control del archivo PWM_H

#include <stdint.h> // Incluye la biblioteca base para el uso de tipos de enteros definidos

// --- Prototipos de funciones para el control electrónico del servomotor ---
void PWM_Init(void);   // Inicializa el bloque generador PWM, ajustando el divisor de reloj para una frecuencia de 50 Hz
void PWM_Abrir(void);  // Modifica el registro de comparación PWM para enviar el pulso correspondiente a la posición abierta
void PWM_Cerrar(void); // Modifica el registro de comparación PWM para enviar el pulso correspondiente a la posición cerrada

#endif /* PWM_H */ // Fin de la declaración preventiva de la cabecera PWM
