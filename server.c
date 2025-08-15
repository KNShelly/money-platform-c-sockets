#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>

#define PORT 12345
#define MAX_CLIENTS 10
#define BUFFER_SIZE 1024

SOCKET clients[MAX_CLIENTS];
int balances[MAX_CLIENTS];
int clientCount = 0;

void broadcastMessage(char *message, int exclude) {
    for (int i = 0; i < clientCount; i++) {
        if (i != exclude) {
            send(clients[i], message, strlen(message), 0);
        }
    }
}

int main() {
    WSADATA wsa;
    SOCKET serverSocket, newSocket;
    struct sockaddr_in server, client;
    int c, i;
    char buffer[BUFFER_SIZE];

    WSAStartup(MAKEWORD(2, 2), &wsa);
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    bind(serverSocket, (struct sockaddr *)&server, sizeof(server));
    listen(serverSocket, 3);
    c = sizeof(struct sockaddr_in);

    fd_set readfds;

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(serverSocket, &readfds);
        for (i = 0; i < clientCount; i++) {
            FD_SET(clients[i], &readfds);
        }
        select(0, &readfds, NULL, NULL, NULL);

        if (FD_ISSET(serverSocket, &readfds)) {
            newSocket = accept(serverSocket, (struct sockaddr *)&client, &c);
            if (clientCount < MAX_CLIENTS) {
                clients[clientCount] = newSocket;
                balances[clientCount] = 0;
                clientCount++;
            }
        }

        for (i = 0; i < clientCount; i++) {
            if (FD_ISSET(clients[i], &readfds)) {
                int valread = recv(clients[i], buffer, BUFFER_SIZE, 0);
                if (valread <= 0) {
                    closesocket(clients[i]);
                    for (int j = i; j < clientCount - 1; j++) {
                        clients[j] = clients[j + 1];
                        balances[j] = balances[j + 1];
                    }
                    clientCount--;
                } else {
                    buffer[valread] = '\0';
                    char response[BUFFER_SIZE];
                    if (strncmp(buffer, "DEPOSIT", 7) == 0) {
                        int amount = atoi(buffer + 8);
                        balances[i] += amount;
                        sprintf(response, "Deposited %d. New balance = %d\n", amount, balances[i]);
                        send(clients[i], response, strlen(response), 0);
                    } else if (strncmp(buffer, "BALANCE", 7) == 0) {
                        sprintf(response, "Your balance = %d\n", balances[i]);
                        send(clients[i], response, strlen(response), 0);
                    } else if (strncmp(buffer, "SEND", 4) == 0) {
                        int amount, targetId;
                        sscanf(buffer + 5, "%d %d", &amount, &targetId);
                        if (targetId > 0 && targetId <= clientCount && balances[i] >= amount) {
                            balances[i] -= amount;
                            balances[targetId - 1] += amount;
                            sprintf(response, "Sent %d to Client %d. New balance = %d\n", amount, targetId, balances[i]);
                            send(clients[i], response, strlen(response), 0);
                            sprintf(response, "You received %d from Client %d. New balance = %d\n", amount, i + 1, balances[targetId - 1]);
                            send(clients[targetId - 1], response, strlen(response), 0);
                        } else {
                            sprintf(response, "Transaction failed\n");
                            send(clients[i], response, strlen(response), 0);
                        }
                    } else {
                        sprintf(response, "Unknown command\n");
                        send(clients[i], response, strlen(response), 0);
                    }
                }
            }
        }
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}
