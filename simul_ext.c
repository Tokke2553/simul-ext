#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "cabeceras.h"

#define LONGITUD_COMANDO 100

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);
int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2);
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup);
int BuscaFich(EXT_ENTRADA_DIR *directorio, char *nombre);
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos);
int Renombrar(EXT_ENTRADA_DIR *directorio, char *nombreantiguo, char *nombrenuevo);
int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_DATOS *memdatos, char *nombre);
int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps,
           EXT_SIMPLE_SUPERBLOCK *ext_superblock, char *nombre);
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps,
           EXT_SIMPLE_SUPERBLOCK *ext_superblock, EXT_DATOS *memdatos,
           char *nombreorigen, char *nombredestino);
void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich);
void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich);
void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich);
void GrabarDatos(EXT_DATOS *memdatos, FILE *fich);

int main()
{
    char comando[LONGITUD_COMANDO];
    char orden[LONGITUD_COMANDO];
    char argumento1[LONGITUD_COMANDO];
    char argumento2[LONGITUD_COMANDO];

    int leidos;
    EXT_SIMPLE_SUPERBLOCK ext_superblock;
    EXT_BYTE_MAPS ext_bytemaps;
    EXT_BLQ_INODOS ext_blq_inodos;
    EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
    EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
    EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];
    FILE *fent;

    // Lectura del fichero completo de una sola vez
    fent = fopen("particion.bin", "r+b");
    if (fent == NULL) {
        printf("ERROR: No se puede abrir particion.bin\n");
        return 1;
    }

    leidos = fread(datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent);
    if (leidos != MAX_BLOQUES_PARTICION) {
        printf("ERROR: particion.bin esta incompleto\n");
        fclose(fent);
        return 1;
    }

    memcpy(&ext_superblock, &datosfich[0], SIZE_BLOQUE);
    memcpy(&ext_bytemaps, &datosfich[1], SIZE_BLOQUE);
    memcpy(&ext_blq_inodos, &datosfich[2], SIZE_BLOQUE);
    memcpy(directorio, &datosfich[3], sizeof(directorio));
    memcpy(memdatos, &datosfich[4], MAX_BLOQUES_DATOS * SIZE_BLOQUE);

    // Bucle de tratamiento de comandos
    for (;;) {
        do {
            printf(">> ");
            if (fgets(comando, LONGITUD_COMANDO, stdin) == NULL) {
                fclose(fent);
                return 0;
            }
        } while (ComprobarComando(comando, orden, argumento1, argumento2) != 0);

        if (strcmp(orden, "info") == 0) {
            LeeSuperBloque(&ext_superblock);
        }
        else if (strcmp(orden, "bytemaps") == 0) {
            Printbytemaps(&ext_bytemaps);
        }
        else if (strcmp(orden, "dir") == 0) {
            Directorio(directorio, &ext_blq_inodos);
        }
        else if (strcmp(orden, "rename") == 0) {
            if (Renombrar(directorio, argumento1, argumento2) == 0)
                Grabarinodosydirectorio(directorio, &ext_blq_inodos, fent);
        }
        else if (strcmp(orden, "imprimir") == 0) {
            Imprimir(directorio, &ext_blq_inodos, memdatos, argumento1);
        }
        else if (strcmp(orden, "remove") == 0) {
            if (Borrar(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, argumento1) == 0) {
                Grabarinodosydirectorio(directorio, &ext_blq_inodos, fent);
                GrabarByteMaps(&ext_bytemaps, fent);
                GrabarSuperBloque(&ext_superblock, fent);
            }
        }
        else if (strcmp(orden, "copy") == 0) {
            if (Copiar(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, memdatos,
                       argumento1, argumento2) == 0) {
                Grabarinodosydirectorio(directorio, &ext_blq_inodos, fent);
                GrabarByteMaps(&ext_bytemaps, fent);
                GrabarSuperBloque(&ext_superblock, fent);
                GrabarDatos(memdatos, fent);
            }
        }
        else if (strcmp(orden, "salir") == 0) {
            fclose(fent);
            return 0;
        }
    }
}

int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2)
{
    int i;

    orden[0] = '\0';
    argumento1[0] = '\0';
    argumento2[0] = '\0';
    sscanf(strcomando, "%s %s %s", orden, argumento1, argumento2);

    if (orden[0] == '\0')
        return 1;

    for (i = 0; orden[i] != '\0'; i++)
        orden[i] = tolower(orden[i]);

    if (strcmp(orden, "info") == 0 || strcmp(orden, "bytemaps") == 0 ||
        strcmp(orden, "dir") == 0 || strcmp(orden, "salir") == 0)
        return 0;

    if (strcmp(orden, "imprimir") == 0 || strcmp(orden, "remove") == 0) {
        if (argumento1[0] == '\0') {
            printf("ERROR: Falta el nombre del fichero\n");
            return 1;
        }
        return 0;
    }

    if (strcmp(orden, "rename") == 0 || strcmp(orden, "copy") == 0) {
        if (argumento2[0] == '\0') {
            printf("ERROR: Faltan los nombres de los ficheros\n");
            return 1;
        }
        return 0;
    }

    printf("ERROR: Comando ilegal [bytemaps,copy,dir,info,imprimir,rename,remove,salir]\n");
    return 1;
}

void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup)
{
    printf("Bloque %u Bytes\n", psup->s_block_size);
    printf("inodos particion = %u\n", psup->s_inodes_count);
    printf("inodos libres = %u\n", psup->s_free_inodes_count);
    printf("Bloques particion = %u\n", psup->s_blocks_count);
    printf("Bloques libres = %u\n", psup->s_free_blocks_count);
    printf("Primer bloque de datos = %u\n", psup->s_first_data_block);
}

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps)
{
    int i;

    printf("Inodos :");
    for (i = 0; i < MAX_INODOS; i++)
        printf("%d ", ext_bytemaps->bmap_inodos[i]);

    printf("\nBloques [0-25] :");
    for (i = 0; i < 25; i++)
        printf("%d ", ext_bytemaps->bmap_bloques[i]);
    printf("\n");
}

int BuscaFich(EXT_ENTRADA_DIR *directorio, char *nombre)
{
    int i;

    for (i = 1; i < MAX_FICHEROS; i++) {
        if (directorio[i].dir_inodo != NULL_INODO && strcmp(directorio[i].dir_nfich, nombre) == 0)
            return i;
    }
    return -1;
}

void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos)
{
    int i, j, inodo;

    for (i = 1; i < MAX_FICHEROS; i++) {
        inodo = directorio[i].dir_inodo;
        if (inodo != NULL_INODO) {
            printf("%-17s tamaño:%-8u inodo:%d bloques:", directorio[i].dir_nfich,
                   inodos->blq_inodos[inodo].size_fichero, inodo);
            for (j = 0; j < MAX_NUMS_BLOQUE_INODO; j++) {
                if (inodos->blq_inodos[inodo].i_nbloque[j] != NULL_BLOQUE)
                    printf(" %d", inodos->blq_inodos[inodo].i_nbloque[j]);
            }
            printf("\n");
        }
    }
}

int Renombrar(EXT_ENTRADA_DIR *directorio, char *nombreantiguo, char *nombrenuevo)
{
    int pos;

    pos = BuscaFich(directorio, nombreantiguo);
    if (pos == -1) {
        printf("ERROR: Fichero %s no encontrado\n", nombreantiguo);
        return -1;
    }
    if (BuscaFich(directorio, nombrenuevo) != -1) {
        printf("ERROR: El fichero %s ya existe\n", nombrenuevo);
        return -1;
    }
    if (strlen(nombrenuevo) >= LEN_NFICH) {
        printf("ERROR: El nombre no puede tener mas de %d caracteres\n", LEN_NFICH - 1);
        return -1;
    }

    strcpy(directorio[pos].dir_nfich, nombrenuevo);
    return 0;
}

int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_DATOS *memdatos, char *nombre)
{
    char texto[MAX_NUMS_BLOQUE_INODO * SIZE_BLOQUE + 1];
    int pos, inodo, bloque, i;

    pos = BuscaFich(directorio, nombre);
    if (pos == -1) {
        printf("ERROR: Fichero %s no encontrado\n", nombre);
        return -1;
    }

    inodo = directorio[pos].dir_inodo;
    for (i = 0; i < MAX_NUMS_BLOQUE_INODO; i++) {
        bloque = inodos->blq_inodos[inodo].i_nbloque[i];
        if (bloque != NULL_BLOQUE)
            memcpy(&texto[i * SIZE_BLOQUE], &memdatos[bloque - PRIM_BLOQUE_DATOS], SIZE_BLOQUE);
    }

    texto[inodos->blq_inodos[inodo].size_fichero] = '\0';
    puts(texto);
    return 0;
}

int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps,
           EXT_SIMPLE_SUPERBLOCK *ext_superblock, char *nombre)
{
    int pos, inodo, bloque, i;

    pos = BuscaFich(directorio, nombre);
    if (pos == -1) {
        printf("ERROR: Fichero %s no encontrado\n", nombre);
        return -1;
    }

    inodo = directorio[pos].dir_inodo;
    for (i = 0; i < MAX_NUMS_BLOQUE_INODO; i++) {
        bloque = inodos->blq_inodos[inodo].i_nbloque[i];
        if (bloque != NULL_BLOQUE) {
            ext_bytemaps->bmap_bloques[bloque] = 0;
            ext_superblock->s_free_blocks_count++;
            inodos->blq_inodos[inodo].i_nbloque[i] = NULL_BLOQUE;
        }
    }

    inodos->blq_inodos[inodo].size_fichero = 0;
    ext_bytemaps->bmap_inodos[inodo] = 0;
    ext_superblock->s_free_inodes_count++;

    strcpy(directorio[pos].dir_nfich, "");
    directorio[pos].dir_inodo = NULL_INODO;
    return 0;
}

int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps,
           EXT_SIMPLE_SUPERBLOCK *ext_superblock, EXT_DATOS *memdatos,
           char *nombreorigen, char *nombredestino)
{
    int pos, libre, origen, destino, bloque, nuevo, i;
    unsigned int tamano, necesarios;

    pos = BuscaFich(directorio, nombreorigen);
    if (pos == -1) {
        printf("ERROR: Fichero %s no encontrado\n", nombreorigen);
        return -1;
    }
    if (BuscaFich(directorio, nombredestino) != -1) {
        printf("ERROR: El fichero %s ya existe\n", nombredestino);
        return -1;
    }
    if (strlen(nombredestino) >= LEN_NFICH) {
        printf("ERROR: El nombre no puede tener mas de %d caracteres\n", LEN_NFICH - 1);
        return -1;
    }

    origen = directorio[pos].dir_inodo;
    tamano = inodos->blq_inodos[origen].size_fichero;
    necesarios = (tamano + SIZE_BLOQUE - 1) / SIZE_BLOQUE;

    libre = 1;
    while (libre < MAX_FICHEROS && directorio[libre].dir_inodo != NULL_INODO)
        libre++;

    destino = 0;
    while (destino < MAX_INODOS && ext_bytemaps->bmap_inodos[destino] == 1)
        destino++;

    if (libre == MAX_FICHEROS || destino == MAX_INODOS ||
        ext_superblock->s_free_blocks_count < necesarios) {
        printf("ERROR: No hay espacio en la particion\n");
        return -1;
    }

    strcpy(directorio[libre].dir_nfich, nombredestino);
    directorio[libre].dir_inodo = destino;

    inodos->blq_inodos[destino].size_fichero = tamano;
    ext_bytemaps->bmap_inodos[destino] = 1;
    ext_superblock->s_free_inodes_count--;

    for (i = 0; i < MAX_NUMS_BLOQUE_INODO; i++) {
        bloque = inodos->blq_inodos[origen].i_nbloque[i];
        if (bloque != NULL_BLOQUE) {
            nuevo = PRIM_BLOQUE_DATOS;
            while (ext_bytemaps->bmap_bloques[nuevo] == 1)
                nuevo++;

            memcpy(&memdatos[nuevo - PRIM_BLOQUE_DATOS], &memdatos[bloque - PRIM_BLOQUE_DATOS], SIZE_BLOQUE);
            inodos->blq_inodos[destino].i_nbloque[i] = nuevo;
            ext_bytemaps->bmap_bloques[nuevo] = 1;
            ext_superblock->s_free_blocks_count--;
        }
    }
    return 0;
}

void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich)
{
    fseek(fich, 2 * SIZE_BLOQUE, SEEK_SET);
    fwrite(inodos, SIZE_BLOQUE, 1, fich);
    fseek(fich, 3 * SIZE_BLOQUE, SEEK_SET);
    fwrite(directorio, sizeof(EXT_ENTRADA_DIR), MAX_FICHEROS, fich);
    fflush(fich);
}

void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich)
{
    fseek(fich, SIZE_BLOQUE, SEEK_SET);
    fwrite(ext_bytemaps, SIZE_BLOQUE, 1, fich);
    fflush(fich);
}

void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich)
{
    fseek(fich, 0, SEEK_SET);
    fwrite(ext_superblock, SIZE_BLOQUE, 1, fich);
    fflush(fich);
}

void GrabarDatos(EXT_DATOS *memdatos, FILE *fich)
{
    fseek(fich, PRIM_BLOQUE_DATOS * SIZE_BLOQUE, SEEK_SET);
    fwrite(memdatos, SIZE_BLOQUE, MAX_BLOQUES_DATOS, fich);
    fflush(fich);
}
