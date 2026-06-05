/*************************************************************************************************
 * Archivo:       I2C.h
 * Descripción:   Definición de macros, registros y prototipos de funciones para el manejo del
 * módulo I2C0, la pantalla OLED y el módulo de reloj en tiempo real DS3231.
 *************************************************************************************************/
#ifndef I2C_H // Directiva de preprocesador para evitar inclusiones múltiples del archivo
#define I2C_H // Define el macro I2C_H indicando que el archivo ya fue incluido

#include <stdint.h> // Incluye la biblioteca estándar para el uso de tipos de datos de tamaño fijo

// --- Direcciones I2C de los dispositivos esclavos ---
#define OLED_I2C_ADDR 0x3C   // Dirección I2C típica de la pantalla OLED SSD1315/SSD1306 (7 bits)
#define DS3231_I2C_ADDR 0x68 // Dirección I2C del módulo de Reloj en Tiempo Real (RTC) DS3231 (7 bits)

// --- Estados del sistema para la retroalimentación visual en la pantalla ---
#define ESTADO_CERRADO 0 // Macro que representa el estado de la cerradura bloqueada/cerrada
#define ESTADO_ABIERTO 1 // Macro que representa el estado de la cerradura desbloqueada/abierta
#define ESTADO_INTRUSO 2 // Macro que representa el estado de alarma por intento de intrusión

// --- Prototipos de funciones para el control del hardware I2C0 ---
void I2C0_Init(void);                                             // Inicializa y configura el módulo I2C0 del microcontrolador
void I2C0_WriteCommand(uint8_t command);                          // Envía un comando de configuración a través del bus I2C0
void I2C0_WriteData(uint8_t data);                                // Envía un byte de datos de visualización a través del bus I2C0
void I2C0_ObtenerHora(char *buffer);                              // Lee la hora actual del RTC DS3231 y la guarda en un buffer de texto
void I2C0_ConfigurarHora(uint8_t hora, uint8_t min, uint8_t seg); // Sobrescribe la hora, minutos y segundos almacenados en el RTC DS3231

// --- Prototipos de funciones para el control de la Interfaz OLED ---
void OLED_Init(void);                                                     // Inicializa la pantalla OLED enviando la secuencia de arranque
void OLED_SetCursor(uint8_t page, uint8_t col);                           // Posiciona el cursor de la pantalla en la página y columna especificadas
void OLED_LimpiarPantalla(void);                                          // Apaga todos los píxeles para limpiar el contenido de la pantalla OLED
void OLED_MostrarContrasena(uint8_t digitos[4], uint8_t posicion_cursor); // Imprime en pantalla la contraseña ingresada y señala el dígito a editar
void OLED_MostrarEstado(uint8_t estado);                                  // Muestra un mensaje en pantalla basado en el estado actual del sistema

#endif /* I2C_H */ // Fin de la directiva de compilación condicional para la cabecera
