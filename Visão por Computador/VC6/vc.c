//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//           INSTITUTO POLITÉCNICO DO CÁVADO E DO AVE
//                          2022/2023
//             ENGENHARIA DE SISTEMAS INFORMÁTICOS
//                    VISÃO POR COMPUTADOR
//
//             [  DUARTE DUQUE - dduque@ipca.pt  ]
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

// Desabilita (no MSVC++) warnings de funções não seguras
#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <malloc.h>
#include <stdlib.h>
#include "vc.h"

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//            FUNÇÕES: ALOCAR E LIBERTAR UMA IMAGEM
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

IVC *vc_image_new(int width, int height, int channels, int levels) {
    IVC *image = (IVC *) malloc(sizeof(IVC));
    if(image == NULL) return NULL;
    if((levels <= 0) || (levels > 255)) return NULL;

    image->width = width;
    image->height = height;
    image->channels = channels;
    image->levels = levels;
    image->bytesperline = image->width * image->channels;
    image->data = (unsigned char *) malloc(image->width * image->height * image->channels * sizeof(char));

    if(image->data == NULL) {
        return vc_image_free(image);
    }
    return image;
}

IVC *vc_image_free(IVC *image) {
    if(image != NULL) {
        if(image->data != NULL) {
            free(image->data);
            image->data = NULL;
        }
        free(image);
        image = NULL;
    }
    return image;
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//    FUNÇÕES: LEITURA E ESCRITA DE IMAGENS (PBM, PGM E PPM)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

char *netpbm_get_token(FILE *file, char *tok, int len) {
    char *t;
    int c;
    for(;;) {
        while(isspace(c = getc(file)));
        if(c != '#') break;
        do c = getc(file);
        while((c != '\n') && (c != EOF));
        if(c == EOF) break;
    }
    t = tok;
    if(c != EOF) {
        do {
            *t++ = c;
            c = getc(file);
        } while((!isspace(c)) && (c != '#') && (c != EOF) && (t - tok < len - 1));
        if(c == '#') ungetc(c, file);
    }
    *t = 0;
    return tok;
}

long int unsigned_char_to_bit(unsigned char *datauchar, unsigned char *databit, int width, int height) {
    int x, y;
    int countbits;
    long int pos, counttotalbytes;
    unsigned char *p = databit;

    *p = 0;
    countbits = 1;
    counttotalbytes = 0;

    for(y=0; y<height; y++) {
        for(x=0; x<width; x++) {
            pos = width * y + x;
            if(countbits <= 8) {
                *p |= (datauchar[pos] == 0) << (8 - countbits);
                countbits++;
            }
            if((countbits > 8) || (x == width - 1)) {
                p++;
                *p = 0;
                countbits = 1;
                counttotalbytes++;
            }
        }
    }
    return counttotalbytes;
}

void bit_to_unsigned_char(unsigned char *databit, unsigned char *datauchar, int width, int height) {
    int x, y;
    int countbits;
    long int pos;
    unsigned char *p = databit;

    countbits = 1;

    for(y=0; y<height; y++) {
        for(x=0; x<width; x++) {
            pos = width * y + x;
            if(countbits <= 8) {
                datauchar[pos] = (*p & (1 << (8 - countbits))) ? 0 : 1;
                countbits++;
            }
            if((countbits > 8) || (x == width - 1)) {
                p++;
                countbits = 1;
            }
        }
    }
}

IVC *vc_read_image(char *filename) {
    FILE *file = NULL;
    IVC *image = NULL;
    unsigned char *tmp;
    char tok[20];
    long int size, sizeofbinarydata;
    int width, height, channels;
    int levels = 255;
    int v;
    
    if((file = fopen(filename, "rb")) != NULL) {
        netpbm_get_token(file, tok, sizeof(tok));

        if(strcmp(tok, "P4") == 0) { channels = 1; levels = 1; }
        else if(strcmp(tok, "P5") == 0) channels = 1;
        else if(strcmp(tok, "P6") == 0) channels = 3;
        else {
            fclose(file);
            return NULL;
        }
        
        if(levels == 1) { // PBM
            if(sscanf(netpbm_get_token(file, tok, sizeof(tok)), "%d", &width) != 1 || 
               sscanf(netpbm_get_token(file, tok, sizeof(tok)), "%d", &height) != 1) {
                fclose(file);
                return NULL;
            }

            image = vc_image_new(width, height, channels, levels);
            if(image == NULL) return NULL;

            sizeofbinarydata = (image->width / 8 + ((image->width % 8) ? 1 : 0)) * image->height;
            tmp = (unsigned char *) malloc(sizeofbinarydata);
            if(tmp == NULL) return 0;

            if((v = fread(tmp, sizeof(unsigned char), sizeofbinarydata, file)) != sizeofbinarydata) {
                vc_image_free(image);
                fclose(file);
                free(tmp);
                return NULL;
            }
            bit_to_unsigned_char(tmp, image->data, image->width, image->height);
            free(tmp);
        }
        else { // PGM ou PPM
            if(sscanf(netpbm_get_token(file, tok, sizeof(tok)), "%d", &width) != 1 || 
               sscanf(netpbm_get_token(file, tok, sizeof(tok)), "%d", &height) != 1 || 
               sscanf(netpbm_get_token(file, tok, sizeof(tok)), "%d", &levels) != 1 || levels <= 0 || levels > 255) {
                fclose(file);
                return NULL;
            }

            image = vc_image_new(width, height, channels, levels);
            if(image == NULL) return NULL;

            size = image->width * image->height * image->channels;

            if((v = fread(image->data, sizeof(unsigned char), size, file)) != size) {
                vc_image_free(image);
                fclose(file);
                return NULL;
            }
        }
        fclose(file);
    }
    return image;
}

int vc_write_image(char *filename, IVC *image) {
    FILE *file = NULL;
    unsigned char *tmp;
    long int totalbytes, sizeofbinarydata;
    
    if(image == NULL) return 0;

    if((file = fopen(filename, "wb")) != NULL) {
        if(image->levels == 1) {
            sizeofbinarydata = (image->width / 8 + ((image->width % 8) ? 1 : 0)) * image->height + 1;
            tmp = (unsigned char *) malloc(sizeofbinarydata);
            if(tmp == NULL) return 0;
            
            fprintf(file, "%s %d %d\n", "P4", image->width, image->height);
            totalbytes = unsigned_char_to_bit(image->data, tmp, image->width, image->height);
            
            if(fwrite(tmp, sizeof(unsigned char), totalbytes, file) != totalbytes) {
                fclose(file);
                free(tmp);
                return 0;
            }
            free(tmp);
        }
        else {
            fprintf(file, "%s %d %d 255\n", (image->channels == 1) ? "P5" : "P6", image->width, image->height);
            if(fwrite(image->data, image->bytesperline, image->height, file) != image->height) {
                fclose(file);
                return 0;
            }
        }
        fclose(file);
        return 1;
    }
    return 0;
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//                    OPERAÇÕES MORFOLÓGICAS
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

// Dilatação: "Engorda" os objetos brancos (255)
int vc_binary_dilate(IVC *src, IVC *dst) {
    int x, y, kx, ky;
    long int pos, posK;
    int flag;

    if (src == NULL || dst == NULL) return 0;
    if (src->width != dst->width || src->height != dst->height || src->channels != dst->channels) return 0;
    if (src->channels != 1) return 0;

    for (y = 1; y < src->height - 1; y++) {
        for (x = 1; x < src->width - 1; x++) {
            pos = y * src->bytesperline + x * src->channels;
            flag = 0; 
            for (ky = -2; ky <= 2; ky++) {
                for (kx = -2; kx <= 2; kx++) {
                    posK = (y + ky) * src->bytesperline + (x + kx) * src->channels;
                    if (src->data[posK] == 255) flag = 1;
                }
            }
            if (flag == 1) dst->data[pos] = 255;
            else dst->data[pos] = 0;
        }
    }
    return 1;
}

// Erosão: "Come" as bordas dos objetos brancos (255)
int vc_binary_erode(IVC *src, IVC *dst) {
    int x, y, kx, ky;
    long int pos, posK;
    int flag;

    if (src == NULL || dst == NULL) return 0;
    if (src->width != dst->width || src->height != dst->height || src->channels != dst->channels) return 0;
    if (src->channels != 1) return 0;

    for (y = 1; y < src->height - 1; y++) {
        for (x = 1; x < src->width - 1; x++) {
            pos = y * src->bytesperline + x * src->channels;
            flag = 1; 
            // Kernel Vertical de 5 de altura (ky de -2 a 2) e 1 de largura (kx fixo a 0)
            for (ky = -2; ky <= 2; ky++) {
                for (kx = 0; kx <= 0; kx++) { // Só olha para cima e para baixo!
                    posK = (y + ky) * src->bytesperline + (x + kx) * src->channels;
                    if (src->data[posK] == 0) {
                        flag = 0; 
                    }
                }
            }
            if (flag == 1) dst->data[pos] = 255;
            else dst->data[pos] = 0;
        }
    }
    return 1;
}

// Abertura: Erosão seguida de Dilatação (Remove ruído pequeno do fundo)
int vc_binary_open(IVC *src, IVC *dst) {
    IVC *tmp;
    if (src == NULL || dst == NULL) return 0;

    tmp = vc_image_new(src->width, src->height, src->channels, src->levels);
    if (tmp == NULL) return 0;

    vc_binary_erode(src, tmp);
    vc_binary_dilate(tmp, dst);

    vc_image_free(tmp);
    return 1;
}

// Fecho: Dilatação seguida de Erosão (Tapa buracos dentro dos objetos)
int vc_binary_close(IVC *src, IVC *dst) {
    IVC *tmp;
    if (src == NULL || dst == NULL) return 0;

    tmp = vc_image_new(src->width, src->height, src->channels, src->levels);
    if (tmp == NULL) return 0;

    vc_binary_dilate(src, tmp);
    vc_binary_erode(tmp, dst);

    vc_image_free(tmp);
    return 1;
}