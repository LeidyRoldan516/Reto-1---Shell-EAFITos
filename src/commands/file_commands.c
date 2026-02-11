/**
 * @file file_commands.c
 * @brief Comandos para manipulación y visualización de archivos.
 * 
 * Implementa funcionalidades similares a 'ls' (listar) y 'cat' (leer) de Unix,
 * interactuando con las APIs del sistema de archivos.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h> // Librería POSIX para manejo de directorios
#include "commands.h"
#include <fcntl.h>   // abrir()
#include <unistd.h>  // leer(), escribir(), cerrar()
#include <sys/stat.h> // mkdir
#include <errno.h>    // errno, EEXIST


/**
 * @brief Comando LISTAR (ls)
 * 
 * Abre el directorio actual (".") e itera sobre sus entradas para mostrar los nombres.
 * 
 * @param args Argumentos del comando (ignorados en esta versión simple).
 */
void cmd_listar(char **args) {
    DIR *d;               // Puntero al flujo del directorio
    struct dirent *dir;   // Estructura que representa una entrada (archivo/carpeta)

    // opendir(): Abre un flujo de directorio correspondiente al directorio dado.
    d = opendir(".");
    
    if (d) {
        printf("Archivos en el directorio actual:\n");
        // readdir(): Lee la siguiente entrada del directorio. Retorna NULL al final.
        while ((dir = readdir(d)) != NULL) {
            // Filtramos las entradas especiales "." (actual) y ".." (padre) para limpiar la salida
            if (strcmp(dir->d_name, ".") != 0 && strcmp(dir->d_name, "..") != 0) {
                printf("  %s\n", dir->d_name);
            }
        }
        // closedir(): Cierra el flujo y libera recursos asociados.
        closedir(d);
    } else {
        // perror(): Imprime un mensaje de error descriptivo basado en el valor global 'errno'
        perror("Error al abrir directorio");
    }
    (void)args;
}

/**
 * @brief Comando LEER (cat)
 * 
 * Abre un archivo en modo lectura, lee su contenido caracter por caracter
 * y lo imprime en la terminal.
 * 
 * @param args args[1] debe contener la ruta o nombre del archivo a leer.
 */
void cmd_leer(char **args) {
    // Validación básica: ¿El usuario pasó el nombre del archivo?
    if (args[1] == NULL) {
        printf("Error: Debes especificar un archivo para leer.\nUso: leer <nombre_archivo>\n");
        return;
    }

    // fopen(): Abre el archivo especificado en modo lectura ("r").
    // Retorna un puntero a FILE o NULL si falla (ej. archivo no existe).
    FILE *fp = fopen(args[1], "r");
    if (fp == NULL) {
        printf("Error: No se pudo abrir el archivo '%s'. Verifique que exista.\n", args[1]);
        return;
    }

    char ch;
    // fgetc(): Lee el siguiente caracter del flujo.
    // El bucle continúa hasta encontrar EOF (End Of File).
    while ((ch = fgetc(fp)) != EOF) {
        // putchar(): Escribe un caracter en la salida estándar (consola).
        putchar(ch);
    }
    printf("\n"); // Salto de línea estético al final

    // fclose(): Es crítico cerrar los archivos para evitar fugas de recursos.
    fclose(fp);
}

/**
 * @brief Comando COPIAR
 *
 * Copia el contenido de un archivo origen a un archivo destino.
 * Uso: copiar <origen> <destino>
 */
void cmd_copiar(char **args) {
    // 1) Validar argumentos
    if (args[1] == NULL || args[2] == NULL) {
        printf("Uso: copiar <origen> <destino>\nEjemplo: copiar a.txt b.txt\n");
        return;
    }

    const char *origen = args[1];
    const char *destino = args[2];

    // 2) Abrir archivo origen (solo lectura)
    int fd_in = open(origen, O_RDONLY);
    if (fd_in < 0) {
        perror("Error abriendo archivo origen");
        return;
    }

    // 3) Abrir o crear archivo destino
    int fd_out = open(destino, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd_out < 0) {
        perror("Error abriendo/creando archivo destino");
        close(fd_in);
        return;
    }

    // 4) Copiar usando un buffer
    char buffer[4096];
    ssize_t bytes_leidos;

    while ((bytes_leidos = read(fd_in, buffer, sizeof(buffer))) > 0) {
        if (write(fd_out, buffer, bytes_leidos) < 0) {
            perror("Error escribiendo en destino");
            close(fd_in);
            close(fd_out);
            return;
        }
    }

    if (bytes_leidos < 0) {
        perror("Error leyendo archivo origen");
    } else {
        printf("Archivo copiado exitosamente: %s -> %s\n", origen, destino);
    }
    

    // 5) Cerrar archivos
    close(fd_in);
    close(fd_out);
}

 /**
 * @brief Comando CREAR
 *
 * Crea un archivo vacío. Si el usuario pasa un nombre sin ruta,
 * lo crea por defecto dentro de la carpeta "pruebas/".
 * Uso: crear <archivo>
 */
void cmd_crear(char **args) {
    if (args[1] == NULL) {
        printf("Uso: crear <archivo>\nEjemplo: crear nuevo.txt\nEjemplo: crear pruebas/nuevo.txt\n");
        return;
    }

    const char *entrada = args[1];

    // 1) Asegurar que exista la carpeta "pruebas"
    if (mkdir("pruebas", 0755) < 0 && errno != EEXIST) {
        perror("No se pudo crear la carpeta 'pruebas'");
        return;
    }

    // 2) Construir la ruta final:
    // - Si el usuario ya puso una ruta (contiene '/'), usamos esa tal cual.
    // - Si no, la guardamos en "pruebas/<nombre>"
    char ruta_final[512];

    if (strchr(entrada, '/') != NULL) {
        // ya viene con ruta
        snprintf(ruta_final, sizeof(ruta_final), "%s", entrada);
    } else {
        // sin ruta -> por defecto en pruebas/
        snprintf(ruta_final, sizeof(ruta_final), "pruebas/%s", entrada);
    }

    // 3) Crear archivo de forma segura: falla si ya existe
    int fd = open(ruta_final, O_WRONLY | O_CREAT | O_EXCL, 0644);
    if (fd < 0) {
        perror("No se pudo crear el archivo (puede que ya exista)");
        return;
    }

    close(fd);
    printf("Archivo creado exitosamente: %s\n", ruta_final);
}

/**
 * @brief Comando ELIMINAR
 *
 * Elimina un archivo con confirmación.
 * Si el usuario pasa un nombre sin ruta, asume "pruebas/<nombre>".
 * Uso: eliminar <archivo>
 */
void cmd_eliminar(char **args) {
    if (args[1] == NULL) {
        printf("Uso: eliminar <archivo>\nEjemplo: eliminar hola.txt\nEjemplo: eliminar pruebas/hola.txt\n");
        return;
    }

    const char *entrada = args[1];

    // 1) Construir la ruta final como en 'crear'
    char ruta_final[512];

    if (strchr(entrada, '/') != NULL) {
        snprintf(ruta_final, sizeof(ruta_final), "%s", entrada);
    } else {
        snprintf(ruta_final, sizeof(ruta_final), "pruebas/%s", entrada);
    }

    // 2) Confirmación
    printf("¿Seguro que deseas eliminar '%s'? (s/n): ", ruta_final);

    char resp[16];
    if (fgets(resp, sizeof(resp), stdin) == NULL) {
        printf("\nEntrada inválida. Cancelado.\n");
        return;
    }

    if (resp[0] != 's' && resp[0] != 'S') {
        printf("Eliminación cancelada.\n");
        return;
    }

    // 3) Eliminar archivo
    if (remove(ruta_final) != 0) {
        perror("No se pudo eliminar el archivo");
        return;
    }

    printf("Archivo eliminado: %s\n", ruta_final);
}
