#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

// Глобальные переменные для метрик
int total_requests = 0;
int successful_requests = 0;
int failed_requests = 0;
pthread_mutex_t metrics_mutex = PTHREAD_MUTEX_INITIALIZER;

// Функция для обработки HTTP-запросов (метрики для Prometheus)
void* http_server(void* arg) {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);
    char buffer[1024] = {0};
    
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == 0) {
        return NULL;
    }
    
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(9090);
    
    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        return NULL;
    }
    
    if (listen(server_fd, 3) < 0) {
        return NULL;
    }
    
    printf("📊 Метрики доступны на порту 9090/metrics\n");
    
    while(1) {
        new_socket = accept(server_fd, (struct sockaddr*)&address, (socklen_t*)&addrlen);
        if (new_socket < 0) {
            continue;
        }
        
        memset(buffer, 0, sizeof(buffer));
        read(new_socket, buffer, 1024);
        
        if (strstr(buffer, "GET /metrics")) {
            pthread_mutex_lock(&metrics_mutex);
            
            char response[2048];
            snprintf(response, sizeof(response),
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: text/plain\r\n\r\n"
                "# HELP lab_total_requests Total number of requests\n"
                "# TYPE lab_total_requests counter\n"
                "lab_total_requests %d\n\n"
                "# HELP lab_successful_requests Number of successful requests\n"
                "# TYPE lab_successful_requests counter\n"
                "lab_successful_requests %d\n\n"
                "# HELP lab_failed_requests Number of failed requests\n"
                "# TYPE lab_failed_requests counter\n"
                "lab_failed_requests %d\n",
                total_requests, successful_requests, failed_requests);
            
            pthread_mutex_unlock(&metrics_mutex);
            
            send(new_socket, response, strlen(response), 0);
        } else {
            char* response = "HTTP/1.1 404 Not Found\r\n\r\n";
            send(new_socket, response, strlen(response), 0);
        }
        
        close(new_socket);
    }
    
    return NULL;
}

// Функция для чтения числа с проверкой
int read_int() {
    char buffer[100];
    if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
        return -1;
    }
    
    // Убираем перевод строки
    buffer[strcspn(buffer, "\n")] = 0;
    
    // Пытаемся преобразовать в число
    char* endptr;
    long val = strtol(buffer, &endptr, 10);
    
    if (endptr == buffer || *endptr != '\0' || val <= 0 || val > 1000) {
        return -1;
    }
    
    return (int)val;
}

// Функция ввода массива (модифицированная для работы без интерактива)
int input_array(const char *name, int **arr, int *size, int use_test_data) {
    if (use_test_data) {
        // Используем тестовые данные
        *size = 3;
        *arr = (int*)malloc(*size * sizeof(int));
        if (*arr == NULL) return 0;
        
        (*arr)[0] = 5;
        (*arr)[1] = 10;
        (*arr)[2] = 15;
        
        printf("📋 Использую тестовые данные для массива %s: [5, 10, 15]\n", name);
        return 1;
    }
    
    printf("Введите размер массива %s: ", name);
    *size = read_int();
    
    if (*size <= 0) {
        printf("Ошибка: размер должен быть положительным целым числом.\n");
        return 0;
    }

    *arr = (int*)malloc(*size * sizeof(int));
    if (*arr == NULL) {
        printf("Ошибка выделения памяти.\n");
        return 0;
    }

    printf("Введите %d элементов массива %s:\n", *size, name);
    for (int i = 0; i < *size; i++) {
        int val = read_int();
        if (val == -1) {
            printf("Ошибка ввода элемента.\n");
            free(*arr);
            return 0;
        }
        (*arr)[i] = val;
    }
    return 1;
}

int main(int argc, char* argv[]) {
    // Запускаем HTTP-сервер для метрик
    pthread_t metrics_thread;
    if (pthread_create(&metrics_thread, NULL, http_server, NULL) != 0) {
        printf("Ошибка создания потока для метрик\n");
    }
    pthread_detach(metrics_thread);
    
    // Определяем режим работы
    int use_test_data = 0;
    if (argc > 1 && strcmp(argv[1], "--test") == 0) {
        use_test_data = 1;
        printf("🧪 Режим тестирования с предопределёнными данными\n");
    }
    
    int *K = NULL, *L = NULL;
    int m, n;

    printf("=========================================\n");
    printf("Лабораторная работа №4, Вариант 11\n");
    printf("Мониторинг в Kubernetes\n");
    printf("=========================================\n\n");

    while(1) {
        pthread_mutex_lock(&metrics_mutex);
        total_requests++;
        pthread_mutex_unlock(&metrics_mutex);
        
        printf("\n--- Новый запрос ---\n");
        
        if (!input_array("K", &K, &m, use_test_data)) {
            pthread_mutex_lock(&metrics_mutex);
            failed_requests++;
            pthread_mutex_unlock(&metrics_mutex);
            continue;
        }
        
        if (!input_array("L", &L, &n, use_test_data)) {
            free(K);
            pthread_mutex_lock(&metrics_mutex);
            failed_requests++;
            pthread_mutex_unlock(&metrics_mutex);
            continue;
        }

        int max_val = INT_MIN;
        int found = 0;

        for (int i = 0; i < m; i++) {
            int present_in_L = 0;
            for (int j = 0; j < n; j++) {
                if (K[i] == L[j]) {
                    present_in_L = 1;
                    break;
                }
            }
            if (!present_in_L && K[i] > max_val) {
                max_val = K[i];
                found = 1;
            }
        }

        if (found) {
            printf("\n✅ Результат: %d\n", max_val);
            pthread_mutex_lock(&metrics_mutex);
            successful_requests++;
            pthread_mutex_unlock(&metrics_mutex);
        } else {
            printf("\n❌ Нет элемента в K, отсутствующего в L.\n");
            pthread_mutex_lock(&metrics_mutex);
            failed_requests++;
            pthread_mutex_unlock(&metrics_mutex);
        }

        free(K);
        free(L);
        
        // В тестовом режиме делаем паузу
        if (use_test_data) {
            printf("\n⏳ Ожидание 10 секунд перед следующим запросом...\n");
            sleep(10);
        }
        
        printf("\n---\n");
    }

    return 0;
}
