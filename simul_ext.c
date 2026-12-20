#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "cabeceras.h"

#define LONGITUD_COMANDO 100

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);

int ComprobarComando(char *strcomando);

void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup);

int BuscaFich(EXT_ENTRADA_DIR *directorio, char *nombre);

void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos);

int Renombrar(EXT_ENTRADA_DIR *directorio, char *nombreantiguo, char *nombrenuevo);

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
   if (fent == NULL) {
    perror("Error al abrir particion.bin");
    return 1;
   }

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

      orden = strtok(comando," \n");
      argumento1 = strtok(NULL, " \n");
      argumento2 = strtok(NULL, " \n");
      
      if (strcmp(orden,"dir") == 0){
         Directorio(directorio,&ext_blq_inodos);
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
         Printbytemaps(&ext_bytemaps);
         continue;
      }
      else if(strcmp(orden, "imprimir") == 0){
         if(argumento1 == NULL){
            printf("[!] Error: Has de indicar el archivo a imprimir\n");
            continue;
         }
         Imprimir(directorio,&ext_blq_inodos,memdatos,argumento1);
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
         Renombrar(directorio,argumento1,argumento2);
      }
      else if(strcmp(orden, "remove") == 0){
         if(argumento1 == NULL){
            printf("[!] Error: Has de indicar el archivo a borrar\n");
            continue;
         }
         Borrar(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, argumento1, fent);
      }
      else if(strcmp(orden, "copy") == 0){
         if(argumento1 == NULL){
            printf("[!] Error: Has de indicar el archivo a copiar\n");
            continue;
         }else if(argumento2 == NULL){
            printf("[!] Error: Has de indicar el archivo destino\n");
            continue;
         }
         Copiar(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, memdatos, argumento1, argumento2, fent);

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
      GrabarDatos(&memdatos,fent);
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
      printf("%u ",ext_bytemaps->bmap_inodos[i]);
   }

   printf("\nBloques [0-25]: ");
   for(int i=0;i<25;i++){
      printf("%u ",ext_bytemaps->bmap_bloques[i]);
   }
}

int BuscaFich(EXT_ENTRADA_DIR *directorio, char *nombre){
   for(int i=0;i<MAX_FICHEROS;i++){
      if(strcmp(directorio[i].dir_nfich, nombre) == 0)
      return i;
   }                 //Devuelve -1 porque he aprovechado la función de manera que si lo encuentra el fichero,
   return -1;        //también nos devuelva su inodo, si devolviese 0 podría haber confusión con el inodo 0, -1 == no encontrado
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

int Renombrar(EXT_ENTRADA_DIR *directorio, char *nombreantiguo, char *nombrenuevo){
   if(BuscaFich(directorio,nombreantiguo)==-1){
      printf("[!] Error: Fichero '%s' no encontrado\n",nombreantiguo);
      return 0;
   }

   if(BuscaFich(directorio,nombrenuevo)!=-1){
      printf("[!] Error: Nombre '%s' ya está en uso",nombrenuevo);
      return 0;
   }

   if(strlen(nombrenuevo)>=LEN_NFICH){
      printf("[!] Error: El nuevo nombre supera el tamaño de caracteres\n");
      return 0;
   }  

   int posicion = BuscaFich(directorio,nombreantiguo);
   strcpy(directorio[posicion].dir_nfich,nombrenuevo);
   return 1;
}

int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_DATOS *memdatos, char *nombre){
   if(BuscaFich(directorio,nombre)==-1){
      printf("[!] Error: Fichero '%s' no encontrado",nombre);
      return 0;
   }

   int posicion = BuscaFich(directorio,nombre);
   int nBloques=0;

   for(int i=0;i<MAX_NUMS_BLOQUE_INODO;i++){
         if(inodos->blq_inodos[directorio[posicion].dir_inodo].i_nbloque[i]!=NULL_BLOQUE){
            nBloques++;
         }
   }
   
   unsigned int tam = inodos->blq_inodos[directorio[posicion].dir_inodo].size_fichero;

   for(int i=0;i<nBloques;i++){
      if(tam>512){
         for(int j=0;j<512;j++){
            printf("%c",memdatos[inodos->blq_inodos[directorio[posicion].dir_inodo].i_nbloque[i]-PRIM_BLOQUE_DATOS].dato[j]);
         }
         tam = tam-512;
      }
      else{
         for(int j=0;j<tam;j++){
            printf("%c",memdatos[inodos->blq_inodos[directorio[posicion].dir_inodo].i_nbloque[i]-PRIM_BLOQUE_DATOS].dato[j]);
         }
      }
   }
   printf("\n");
   return 1;
}

int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock, char *nombre,  FILE *fich){

   if(BuscaFich(directorio,nombre)==-1){
      printf("[!] Error: Fichero no encontrado");
      return 0;
   }

   int posicion = BuscaFich(directorio,nombre);
   int nInodo = directorio[posicion].dir_inodo;
   ext_bytemaps->bmap_inodos[nInodo] = 0;
   int nBloques=0;

   for(int i=0;i<MAX_NUMS_BLOQUE_INODO;i++){
         if(inodos->blq_inodos[nInodo].i_nbloque[i]!=NULL_BLOQUE){
            nBloques++;
            ext_bytemaps->bmap_bloques[inodos->blq_inodos[nInodo].i_nbloque[i]] = 0;
            inodos->blq_inodos[nInodo].i_nbloque[i]=NULL_BLOQUE;
         }
   }

   inodos->blq_inodos[nInodo].size_fichero = 0;
   directorio[posicion].dir_nfich[0] = '\0';
   directorio[posicion].dir_inodo = NULL_INODO;
   ext_superblock->s_free_inodes_count++;
   ext_superblock->s_free_blocks_count += nBloques;
   return 1;
}

int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,  FILE *fich){

   if(BuscaFich(directorio,nombreorigen)==-1){
      printf("[!] Error: Fichero '%s' no encontrado",nombreorigen);
      return 0;
   }

   if(BuscaFich(directorio,nombredestino)!=-1){
      printf("[!] Error: Nombre '%s' en uso",nombredestino);
      return 0;
   }

   int posicion = BuscaFich(directorio,nombreorigen);
   int nInodo = directorio[posicion].dir_inodo;
   int nBloques=0;

   int inodoLibre;

   for(int i=3;i<MAX_INODOS;i++){
      if(ext_bytemaps->bmap_inodos[i]==0){
         ext_bytemaps->bmap_inodos[i]=1;
         inodoLibre = i;
         break;
      }
   }

   int posicionNueva;

   for(int i=0;i<MAX_FICHEROS;i++){
      if(directorio[i].dir_inodo == NULL_INODO){
         posicionNueva=i;
         break;
      }
   }
   
   inodos->blq_inodos[inodoLibre].size_fichero = inodos->blq_inodos[nInodo].size_fichero;

   for(int i=0;i<MAX_NUMS_BLOQUE_INODO;i++){
         if(inodos->blq_inodos[nInodo].i_nbloque[i]!=NULL_BLOQUE){
            nBloques++;
            for(int j=4;j<MAX_BLOQUES_PARTICION;j++){
               if(ext_bytemaps->bmap_bloques[j]==0){
                  ext_bytemaps->bmap_bloques[j]=1;
                  inodos->blq_inodos[inodoLibre].i_nbloque[i]=j;
                  memcpy(memdatos[inodos->blq_inodos[inodoLibre].i_nbloque[i]-PRIM_BLOQUE_DATOS].dato,
                     memdatos[inodos->blq_inodos[nInodo].i_nbloque[i]-PRIM_BLOQUE_DATOS].dato,
                     sizeof(memdatos[inodos->blq_inodos[nInodo].i_nbloque[i]-PRIM_BLOQUE_DATOS].dato));
                     break;
               }
            }
   }

   directorio[posicionNueva].dir_inodo = inodoLibre;
   strcpy(directorio[posicionNueva].dir_nfich, nombredestino);
   return 1;
}

void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich){
   fseek(fich, 2 * SIZE_BLOQUE, SEEK_SET);
   fwrite(inodos, SIZE_BLOQUE, 1, fich);

   fseek(fich, 3 * SIZE_BLOQUE, SEEK_SET);
   fwrite(directorio, sizeof(EXT_ENTRADA_DIR), MAX_FICHEROS, fich);
}

void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich){
   fseek(fich, SIZE_BLOQUE, SEEK_SET);
   fwrite(ext_bytemaps, SIZE_BLOQUE, 1, fich);
}

void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich){
   fseek(fich, 0, SEEK_SET);
   fwrite(ext_superblock, SIZE_BLOQUE, 1, fich);
}

void GrabarDatos(EXT_DATOS *memdatos, FILE *fich){
   fseek(fich, PRIM_BLOQUE_DATOS * SIZE_BLOQUE, SEEK_SET);
   fwrite(memdatos, sizeof(EXT_DATOS), MAX_BLOQUES_DATOS, fich);
}
















