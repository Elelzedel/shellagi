#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdlib.h>
#include <pthread.h>
#include <netdb.h>
#include <netinet/tcp.h>

char *SERVER = "192.168.202.241";

char *offset_to_body(char *message) {
    for (int i = 0; message[i] != '\0'; i++) {
        if (
            message[i] == '\r' &&
            message[i + 1] == '\n' &&
            message[i + 2] == '\r' &&
            message[i + 3] == '\n'
        ) {
            return message + i + 4;
        }
    }

    return 0;
}

int get_sock() {
    int sock;
    struct sockaddr_in server;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(80);
    server.sin_addr.s_addr = inet_addr(SERVER);

    connect(sock, (struct sockaddr *)&server, sizeof(server));

    return sock;
}

char *get_hostname(char *ip) {
    struct sockaddr_in sa;
    char *host = (char *)malloc(4096);
    char *service = (char *)malloc(4096);

    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    
    sleep(1);
    
    if (inet_pton(AF_INET, ip, &sa.sin_addr) <= 0) {
        return 0;
    }

    int result = getnameinfo(
        (struct sockaddr *)&sa, sizeof(sa), 
        host, sizeof(host), 
        service, sizeof(service), 
        0
    );

    if (result == 0) {
        return host;
    }

    return 0;
}

char *request(int sock, char *uri) {
    char *response = malloc(10001);

    char http_request[2001];

    sprintf(http_request, "GET %s HTTP/1.1\r\n", uri);
    send(sock, http_request, strlen(http_request), 0);

    sprintf(http_request, "Host: %s\r\n\r\n", get_hostname(SERVER));
    send(sock, http_request, strlen(http_request), 0);

    while (strlen(response) < 10000) {
        if (recv(sock, response+strlen(response), 10000-strlen(response), 0) < 1) {
            break;
        }
    }

    return offset_to_body(response);
}

int main() {
    int sock = get_sock();

    char *db = request(sock, "/database.b64");

    char db_decode[strlen(db) + 28];

    sprintf(db_decode, "echo \"%s\" | base64 --decode", db);

    char db_decoded[strlen(db)];

    FILE *fp = popen(db_decode, "r");
    fgets(db_decoded, sizeof(db_decoded), fp);

    fclose(fp);

    // Decrypted database should be SQLite Format 3
    FILE *fp2 = fopen("database", "w");

    // Differences in integer handling prevent this from working in Python
    for (int i = 0; i < strlen(db_decoded); i++) {
        fprintf(fp2, "%c", db_decoded[i]^'x'^(char)(i%32));
    }

    fclose(fp2);

    close(sock);

    return 0;
}
