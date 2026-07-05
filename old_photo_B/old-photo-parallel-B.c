
#include <pthread.h>
#include <gd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include "image-lib.h"



#define MAX_FILES 1000
pthread_mutex_t stats_mutex;
int images_processed = 0;
double total_processing_time = 0.0;

pthread_mutex_t mutex;
int j = 0;

typedef struct {
    char **files;
    int start_idx;
    int end_idx;
    int file_count;
    gdImagePtr texture_img;
    char *output_dir;
    struct timespec start_time;
    struct timespec end_time;
} ThreadData;

/******************************************************************************
 * process_images()
 *
 * Arguments: arg - ponteiro para uma estrutura ThreadData que contém:
 *                   - Índices do subconjunto de ficheiros a processar
 *                   - Diretório de saída
 *                   - Imagem de textura
 * Returns: void (usa pthread_exit para finalizar a thread)
 * Side-Effects: Cria ficheiros JPEG processados no diretório de saída
 *
 * Description: Função que será executada por cada thread. Processa imagens,
 *              aplicando filtros (contraste, suavização, textura e sépia)
 *              e guarda os ficheiros resultantes no diretório de saída.
 *
 *****************************************************************************/

void *process_images(void *arg) {
    int i = 0;
    ThreadData *data = (ThreadData *)arg;

     clock_gettime(CLOCK_MONOTONIC, &data->start_time);

    char out_file_name[200];
    while (1) {
         
        pthread_mutex_lock(&mutex);
        if (j >= data->file_count) {
            pthread_mutex_unlock(&mutex);
            break;
        }
        i = j++;
        pthread_mutex_unlock(&mutex);

        struct stat file_stat;
        if (stat(data->files[i], &file_stat) != 0 || file_stat.st_size == 0) {
            fprintf(stderr, "Skipping invalid or empty file: %s\n", data->files[i]);
            continue;
        }

        snprintf(out_file_name, sizeof(out_file_name), "%s/%s", data->output_dir, strrchr(data->files[i], '/') + 1);
        if(acess(out_file_name,F_OK) !=-1 ){
            continue;
        }
       
        struct timespec start_time1, end_time1;
        clock_gettime(CLOCK_MONOTONIC, &start_time1);

        gdImagePtr in_img = read_jpeg_file(data->files[i]);
        if (!in_img) {
            fprintf(stderr, "Erro ao ler %s\n", data->files[i]);
            continue;
        }

        gdImagePtr out_contrast_img = contrast_image(in_img);
        if (!out_contrast_img) {
            fprintf(stderr, "Failed to apply contrast filter to %s\n", data->files[i]);
            gdImageDestroy(in_img);
            continue;
        }

        gdImagePtr out_smoothed_img = smooth_image(out_contrast_img);
        if (!out_smoothed_img) {
            fprintf(stderr, "Failed to apply smooth filter to %s\n", data->files[i]);
            gdImageDestroy(in_img);
            gdImageDestroy(out_contrast_img);
            continue;
        }

        gdImagePtr out_textured_img = texture_image(out_smoothed_img, data->texture_img);
        if (!out_textured_img) {
            fprintf(stderr, "Failed to apply texture filter to %s\n", data->files[i]);
            gdImageDestroy(in_img);
            gdImageDestroy(out_contrast_img);
            gdImageDestroy(out_smoothed_img);
            continue;
        }

        gdImagePtr out_sepia_img = sepia_image(out_textured_img);
        if (!out_sepia_img) {
            fprintf(stderr, "Failed to apply sepia filter to %s\n", data->files[i]);
            gdImageDestroy(in_img);
            gdImageDestroy(out_contrast_img);
            gdImageDestroy(out_smoothed_img);
            gdImageDestroy(out_textured_img);
            continue;
        }

        if (write_jpeg_file(out_sepia_img, out_file_name) == 0) {
            fprintf(stderr, "Erro ao salvar %s\n", out_file_name);
        }

        gdImageDestroy(out_smoothed_img);
        gdImageDestroy(out_sepia_img);
        gdImageDestroy(out_contrast_img);
        gdImageDestroy(in_img);

        clock_gettime(CLOCK_MONOTONIC, &end_time1);
        double processing_time = (end_time1.tv_sec - start_time1.tv_sec) +
                                 (end_time1.tv_nsec - start_time1.tv_nsec) / 1e9;

       
        pthread_mutex_lock(&stats_mutex);
        images_processed++;
        total_processing_time += processing_time;
        pthread_mutex_unlock(&stats_mutex);

       

    }

    clock_gettime(CLOCK_MONOTONIC, &data->end_time);
    pthread_exit(NULL);
}


// Updated listen_for_stats function to handle case-insensitive 'S' key input
void *listen_for_stats(void *arg) {
    while (1) {
        char input = getchar();
        if (input == 'S' || input == 's') {
            int remaining_images = ((ThreadData *)arg)->file_count - images_processed;
            double avg_time = images_processed > 0 ? total_processing_time / images_processed : 0.0;
            printf("\nStatistics:\n");
            printf("Images processed: %d\n", images_processed);
            printf("Images remaining: %d\n", remaining_images);
            printf("Average processing time: %.2f seconds\n", avg_time);
        }
    }
    return NULL;
}

/******************************************************************************
 * compare_name()
 *
 * Arguments: a - ponteiro para o primeiro elemento a comparar
 *            b - ponteiro para o segundo elemento a comparar
 * Returns: inteiro (< 0 se 'a' < 'b', 0 se iguais, > 0 se 'a' > 'b')
 * Side-Effects: nenhum
 *
 * Description: Função de comparação usada para ordenar nomes de ficheiros
 *              alfabeticamente, ignorando diferenças entre maiúsculas
 *              e minúsculas.
 *
 *****************************************************************************/
int compare_name(const void *a, const void *b)
{
    const char *file1 = *(const char **)a;
    const char *file2 = *(const char **)b;
    return strcasecmp(file1, file2); // Comparação sem sensibilidade a maiúsculas
}
/******************************************************************************
 * compare_size()
 *
 * Arguments: a - ponteiro para o primeiro elemento a comparar
 *            b - ponteiro para o segundo elemento a comparar
 * Returns: inteiro (< 0 se tamanho de 'a' < 'b', 0 se iguais, > 0 se 'a' > 'b')
 * Side-Effects: nenhum
 *
 * Description: Função de comparação usada para ordenar ficheiros com base no
 *              seu tamanho, em ordem crescente.
 *
 *****************************************************************************/
int compare_size(const void *a, const void *b)
{
    const char *file1 = *(const char **)a;
    const char *file2 = *(const char **)b;

    struct stat stat1, stat2;
    stat(file1, &stat1); // Obtém informações do ficheiro 1
    stat(file2, &stat2); // Obtém informações do ficheiro 2

    // Compara os tamanhos dos ficheiros
    return (stat1.st_size > stat2.st_size) - (stat1.st_size < stat2.st_size);
}

/******************************************************************************
 * main()
 *
 * Arguments: argc - número de argumentos da linha de comando
 *            argv - array de strings com os argumentos da linha de comando
 * Returns: EXIT_SUCCESS em caso de execução bem-sucedida
 *          EXIT_FAILURE em caso de erro
 * Side-Effects: Cria diretório de saída, ficheiros processados e registos
 *
 * Description: Função principal que coordena a leitura dos ficheiros JPEG
 *              num diretório, ordena os ficheiros pelo critério especificado
 *              (-name ou -size), processa-os em paralelo utilizando threads e
 *              regista os tempos de execução.
 *
 *****************************************************************************/
int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Uso: %s <diretorio> <n_threads> <-name|-size>\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *input_dir = argv[1];
    int n_threads = atoi(argv[2]);
    char *sort_type = argv[3];

    struct timespec start_time_total, end_time_total;
    struct timespec start_time_seq, end_time_seq;
    struct timespec start_time_par, end_time_par;


    clock_gettime(CLOCK_MONOTONIC, &start_time_total); // Tempo total
    clock_gettime(CLOCK_MONOTONIC, &start_time_seq); 
    pthread_t threads[n_threads], stats_thread;
    pthread_mutex_init(&stats_mutex, NULL);
    pthread_mutex_init(&mutex, NULL);

    struct dirent *entry;
    char *files[MAX_FILES];
    int file_count = 0;

    DIR *dir = opendir(input_dir);
    if (!dir) {
        perror("Erro ao abrir diretório");
        return EXIT_FAILURE;
    }

    while ((entry = readdir(dir)) != NULL) {
        if (strstr(entry->d_name, ".jpeg")) {
            files[file_count] = malloc(strlen(input_dir) + strlen(entry->d_name) + 2);
            sprintf(files[file_count], "%s/%s", input_dir, entry->d_name);
            file_count++;
        }
    }
    closedir(dir);

    if (file_count == 0) {
        fprintf(stderr, "Nenhum arquivo JPEG encontrado no diretório %s.\n", input_dir);
        return EXIT_FAILURE;
    }

    if (strcmp(sort_type, "-name") == 0) {
        qsort(files, file_count, sizeof(char *), compare_name);
    } else if (strcmp(sort_type, "-size") == 0) {
        qsort(files, file_count, sizeof(char *), compare_size);
    } else {
        fprintf(stderr, "Erro: argumento de ordenação inválido. Use -name ou -size.\n");
        return EXIT_FAILURE;
    }

    char output_dir[200];
    snprintf(output_dir, sizeof(output_dir), "%s/old_photo_PAR_B", input_dir);
    if (access(output_dir, F_OK) != 0 && mkdir(output_dir, 0755) != 0) {
        perror("Erro ao criar diretório de saída");
        return EXIT_FAILURE;
    }

    gdImagePtr texture_img = read_png_file("paper-texture.png");
    if (!texture_img) {
        fprintf(stderr, "Erro ao carregar a textura.\n");
        return EXIT_FAILURE;
    }
    clock_gettime(CLOCK_MONOTONIC, &end_time_seq); 
    clock_gettime(CLOCK_MONOTONIC, &start_time_par);

    //ThreadData data = { .files = files, .file_count = file_count, .output_dir = output_dir, .texture_img = texture_img };
    ThreadData thread_data[n_threads ];

    pthread_create(&stats_thread, NULL, listen_for_stats, &thread_data);

    for (int i = 0; i < n_threads; i++) {
       
        thread_data[i].files = files;
        thread_data[i].output_dir = output_dir;
        thread_data[i].texture_img = texture_img;
        thread_data[i].file_count = file_count;
        pthread_create(&threads[i], NULL, process_images, &thread_data[i]);
        
    }

    for (int i = 0; i < n_threads; i++) {
        pthread_join(threads[i], NULL);
    }
    clock_gettime(CLOCK_MONOTONIC, &end_time_par);

    pthread_cancel(stats_thread);
    pthread_mutex_destroy(&stats_mutex);
    pthread_mutex_destroy(&mutex);

    clock_gettime(CLOCK_MONOTONIC, &end_time_total);
    struct timespec seq_time = diff_timespec(&end_time_seq, &start_time_seq);
    struct timespec par_time = diff_timespec(&end_time_par, &start_time_par);
    struct timespec total_time = diff_timespec(&end_time_total, &start_time_total);
    
    // Regista os tempos em ficheiro
    char timing_file[300];
    snprintf(timing_file, sizeof(timing_file), "%s/../timing_%d-%s.txt", output_dir, n_threads, (strcmp(sort_type, "-name") == 0) ? "name" : "size");
    FILE *fp = fopen(timing_file, "w");
    if (!fp)
    {
        perror("Erro ao criar o arquivo de tempos");
        return EXIT_FAILURE;
    }

    fprintf(fp, "Tempo total: %ld.%09ld segundos\n", total_time.tv_sec, total_time.tv_nsec);
    fprintf(fp, "Tempo paralelo: %ld.%09ld segundos\n", par_time.tv_sec, par_time.tv_nsec);
    fprintf(fp, "Tempo sequencial: %ld.%09ld segundos\n", seq_time.tv_sec, seq_time.tv_nsec);

    if (n_threads > 0)
    {
        for (int i = 0; i < n_threads; i++)
        {
            
            struct timespec thread_time = diff_timespec(&thread_data[i].end_time, &thread_data[i].start_time);
            fprintf(fp, "Thread %d: %ld.%09ld segundos\n", i, thread_time.tv_sec, thread_time.tv_nsec);
        }
    }

    fclose(fp);
    printf("Parallel execution:\n");
    printf("\tseq \t %10ld.%09ld\n", seq_time.tv_sec, seq_time.tv_nsec);
    printf("\tpar \t %10ld.%09ld\n", par_time.tv_sec, par_time.tv_nsec);
    printf("\ttotal \t %10ld.%09ld\n", total_time.tv_sec, total_time.tv_nsec);
 
    gdImageDestroy(texture_img);
    for (int i = 0; i < file_count; i++) {
        free(files[i]);
    }

    return EXIT_SUCCESS;
}