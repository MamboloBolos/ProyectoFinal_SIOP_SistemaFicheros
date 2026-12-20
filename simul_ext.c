#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "cabeceras.h"

#define LONGITUD_COMANDO 100

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);

int ComprobarComando(char *strcomando);

void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup);

int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombre);

void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos);

int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, 
              char *nombreantiguo, char *nombrenuevo);

int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, 
             EXT_DATOS *memdatos, char *nombre);

int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           char *nombre,  FILE *fich);

int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,  FILE *fich);

void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich);

void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich);

void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich);

void GrabarDatos(EXT_DATOS *memdatos, FILE *fich);

int main()
{
   char comando[LONGITUD_COMANDO];
   char *orden;
   char *argumento1;
   char *argumento2;
   
   int i,j;
   unsigned long int m;
   EXT_SIMPLE_SUPERBLOCK ext_superblock;
   EXT_BYTE_MAPS ext_bytemaps;
   EXT_BLQ_INODOS ext_blq_inodos;
   EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
   EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
   EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];
   int entradadir;
   int grabardatos;
   FILE *fent;
   
   // Lectura del fichero completo de una sola vez
   
   
   fent = fopen("particion.bin","r+b");
   fread(&datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent);
   
   if (fent == NULL) {
      perror("Error al abrir particion.bin");
      return 1;
   }


   memcpy(&ext_superblock,(EXT_SIMPLE_SUPERBLOCK *)&datosfich[0], SIZE_BLOQUE);
   memcpy(&directorio,(EXT_ENTRADA_DIR *)&datosfich[3], sizeof(directorio));
   memcpy(&ext_bytemaps,(EXT_BYTE_MAPS *)&datosfich[1], SIZE_BLOQUE);
   memcpy(&ext_blq_inodos,(EXT_BLQ_INODOS *)&datosfich[2], SIZE_BLOQUE);
   memcpy(&memdatos,(EXT_DATOS *)&datosfich[4],MAX_BLOQUES_DATOS*SIZE_BLOQUE);
   
   // Buce de tratamiento de comandos
   for (;;){
      do {
      printf (">> ");
      fflush(stdin);
      fgets(comando, LONGITUD_COMANDO, stdin);
      } while (ComprobarComando(comando) !=0);

      orden = strtok(comando," ");
      argumento1 = strtok(NULL, " ");
      argumento2 = strtok(NULL, " ");

      if (strcmp(orden,"dir")==0){
         Directorio(&directorio,&ext_blq_inodos);
         continue;
      }
      else if(strcmp(orden, "info") == 0){
         if(argumento1!=NULL){
            printf("[!] Error: Comando 'info' no utiliza argumentos\n");
            continue;
         }
         LeeSuperBloque(&ext_superblock);
         continue;
      }
      else if(strcmp(orden, "bytemaps") == 0){
         if(argumento1!=NULL){
            printf("[!] Error: Comando 'bytemaps' no utiliza argumentos\n");
            continue;
         }
         PrintbyteMaps(&ext_bytemaps);
         continue;
      }
      else if(strcmp(orden, "imprimir") == 0){
         if(argumento1 == NULL){
            printf("[!] Error: Has de indicar el archivo a imprimir\n");
         }
         continue;
      }
      else if(strcmp(orden, "rename") == 0){
         if(argumento1 == NULL){
            printf("[!] Error: Has de indicar el archivo a renombrar\n");
            continue;
         }else if(argumento2 == NULL){
            printf("[!] Error: Has de escribir el nuevo nombre\n");
            continue;
         }

      }
      else if(strcmp(orden, "remove") == 0){
         if(argumento1 == NULL){
            printf("[!] Error: Has de indicar el archivo a borrar\n");
            continue;
         }
         
      }
      else if(strcmp(orden, "copy") == 0){
         if(argumento1 == NULL){
            printf("[!] Error: Has de indicar el archivo a copiar\n");
            continue;
         }else if(argumento2 == NULL){
            printf("[!] Error: Has de indicar el archivo destino\n");
            continue;
         }
         
      }else if (strcmp(orden,"salir")==0){
         Grabarinodosydirectorio(&directorio,&ext_blq_inodos,fent);
         GrabarByteMaps(&ext_bytemaps,fent);
         GrabarSuperBloque(&ext_superblock,fent);
         GrabarDatos(&memdatos,fent);
         fclose(fent);
         return 0;
      }else{
         printf("[!] Error: Comando desconocido\n");
         continue;
      }
      
      // Escritura de metadatos en comandos rename, remove, copy     
      Grabarinodosydirectorio(&directorio,&ext_blq_inodos,fent);
      GrabarByteMaps(&ext_bytemaps,fent);
      GrabarSuperBloque(&ext_superblock,fent);
      if (grabardatos)
         GrabarDatos(&memdatos,fent);
      grabardatos = 0;
   }
}

int ComprobarComando(char *strcomando){
   if(strcomando!=NULL && strcomando[0]!='\0'){
      return 0;
   }
   return 1;
}

void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup){
   printf("Tamaño de bloque: %u\n",psup->s_block_size);
   printf("Numero de Inodos: %u\n",psup->s_inodes_count);
   printf("Inodos libres: %u\n",psup->s_free_inodes_count);
   printf("Numero de bloques: %u\n",psup->s_blocks_count);
   printf("Bloques libres: %u\n",psup->s_free_blocks_count);
   printf("Primer bloque de data: %u\n",psup->s_first_data_block);
}

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps){
   printf("Inodos: ");
   for(int i=0;i<24;i++){
      printf("%u ",ext_bytemaps->bmap_inodos);
   }

   printf("\nBloques [0-25]: ");
   for(int i=0;i<25;i++){
      printf("%u ",ext_bytemaps->bmap_bloques);
   }
}

int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombre){
   for(int i=0;i<MAX_FICHEROS;i++){
      if(strcmp(directorio[i].dir_nfich, nombre) == 0)
      return 1;
   }
   return 0;
}

void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos){
   for(int i=1;i<MAX_FICHEROS;i++){
      if(directorio[i].dir_inodo!=NULL_INODO){
         printf("%s\t",directorio[i].dir_nfich);
         printf("Tamaño: %u\t",inodos->blq_inodos[directorio[i].dir_inodo].size_fichero);
         printf("Inodo: %hu\t",directorio[i].dir_inodo);
         printf("Bloques: ");
         for(int j=0;j<MAX_NUMS_BLOQUE_INODO;j++){
            if(inodos->blq_inodos[directorio[i].dir_inodo].i_nbloque[j]!=NULL_BLOQUE){
               printf("%hu ",inodos->blq_inodos[directorio[i].dir_inodo].i_nbloque[j]);
            }
         }
         printf("\n");
      }
   }
}










