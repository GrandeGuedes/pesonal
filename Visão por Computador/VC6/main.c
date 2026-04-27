#include <stdio.h>
#include <stdlib.h>
#include "vc.h"

int main(void) {
    IVC *image_src;
    IVC *image_dst;

    // 1. Carregar a imagem original
    printf("A carregar a imagem 'flir-01.pgm'...\n");
    image_src = vc_read_image("flir-01.pgm");
    
    if (image_src == NULL) {
        printf("Erro: Ficheiro nao encontrado! Confirma se 'flir-01.pgm' esta na pasta do projeto.\n");
        return 0;
    }

    // 2. Criar a imagem de destino (em branco, com as mesmas dimensões)
    image_dst = vc_image_new(image_src->width, image_src->height, image_src->channels, image_src->levels);
    
    if (image_dst == NULL) {
        printf("Erro: Nao foi possivel alocar memoria para a imagem de destino.\n");
        vc_image_free(image_src);
        return 0;
    }

    // [NOTA DE SEGURANÇA] Binarizar a imagem para garantir que a morfologia funciona
    for (int i = 0; i < image_src->bytesperline * image_src->height; i++) {
        if (image_src->data[i] > 127) { 
            image_src->data[i] = 255;
        } else {
            image_src->data[i] = 0;
        }
    }

    // 3. Aplicar a Magia: Erosão seguida de Dilatação (Abertura)
    printf("A remover o ruido (Erosao + Dilatacao)...\n");
    vc_binary_open(image_src, image_dst);

    // 4. Guardar a nova imagem limpa
    if (vc_write_image("flir-01_limpo.pgm", image_dst)) {
        printf("Sucesso! O ficheiro 'flir-01_limpo.pgm' foi gerado na tua pasta.\n");
    } else {
        printf("Erro: Nao foi possivel gravar o ficheiro.\n");
    }

    // 5. Libertar a RAM
    vc_image_free(image_src);
    vc_image_free(image_dst);

    printf("Podes fechar o programa.\n");
    return 0;
}