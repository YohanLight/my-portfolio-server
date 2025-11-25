#undef UNICODE
// Force Windows Vista/7 or later APIs for IPv6 support
#define _WIN32_WINNT 0x0600

#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdlib.h>
#include <stdio.h>

// Link with Ws2_32.lib
#pragma comment (lib, "Ws2_32.lib")

#define DEFAULT_BUFLEN 512
#define DEFAULT_PORT "8080"

// FIX: Some MinGW versions are missing this definition. 
// We define it manually to 27 (the standard Windows value).
#ifndef IPV6_V6ONLY
#define IPV6_V6ONLY 27
#endif

int main(void) 
{
    WSADATA wsaData;
    int iResult;

    SOCKET ListenSocket = INVALID_SOCKET;
    SOCKET ClientSocket = INVALID_SOCKET;

    struct addrinfo *result = NULL;
    struct addrinfo hints;

    // 1. Initialize Winsock
    iResult = WSAStartup(MAKEWORD(2,2), &wsaData);
    if (iResult != 0) {
        printf("WSAStartup failed with error: %d\n", iResult);
        return 1;
    }

    ZeroMemory(&hints, sizeof(hints));
    hints.ai_family = AF_INET6;     // IPv6
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    hints.ai_flags = AI_PASSIVE;    // For binding

    // 2. Resolve the server address and port
    iResult = getaddrinfo(NULL, DEFAULT_PORT, &hints, &result);
    if ( iResult != 0 ) {
        printf("getaddrinfo failed with error: %d\n", iResult);
        WSACleanup();
        return 1;
    }

    // 3. Create a SOCKET for connecting to server
    ListenSocket = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (ListenSocket == INVALID_SOCKET) {
        printf("socket failed with error: %ld\n", WSAGetLastError());
        freeaddrinfo(result);
        WSACleanup();
        return 1;
    }

    // 4. Setup the Dual Stack socket (allows both IPv4 and IPv6 if supported)
    int no = 0;
    // We use the potentially manually defined IPV6_V6ONLY here
    setsockopt(ListenSocket, IPPROTO_IPV6, IPV6_V6ONLY, (char *)&no, sizeof(no));

    // 5. Bind the socket
    iResult = bind( ListenSocket, result->ai_addr, (int)result->ai_addrlen);
    if (iResult == SOCKET_ERROR) {
        printf("bind failed with error: %d\n", WSAGetLastError());
        freeaddrinfo(result);
        closesocket(ListenSocket);
        WSACleanup();
        return 1;
    }

    freeaddrinfo(result);

    // 6. Listen for connections
    iResult = listen(ListenSocket, SOMAXCONN);
    if (iResult == SOCKET_ERROR) {
        printf("listen failed with error: %d\n", WSAGetLastError());
        closesocket(ListenSocket);
        WSACleanup();
        return 1;
    }

    printf("Server listening on IPv6 Port %s...\n", DEFAULT_PORT);

    // 7. Main Loop
    while(1) {
        ClientSocket = accept(ListenSocket, NULL, NULL);
        if (ClientSocket == INVALID_SOCKET) {
            printf("accept failed with error: %d\n", WSAGetLastError());
            continue;
        }

        printf("Client connected!\n");

        FILE *f = fopen("Full stack Developer .pdf", "rb");
        if (f == NULL) {
            char not_found[] = "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n";
            send(ClientSocket, not_found, (int)strlen(not_found), 0);
        } else {
            // Get file size
            fseek(f, 0, SEEK_END);
            long fsize = ftell(f);
            fseek(f, 0, SEEK_SET);

            // Allocate memory
            char *file_content = (char *)malloc(fsize);
            if (file_content) {
                fread(file_content, 1, fsize, f);

                // Send Header
                char header[256];
                sprintf(header, "HTTP/1.1 200 OK\r\nContent-Type: application/pdf\r\nContent-Length: %ld\r\nConnection: close\r\n\r\n", fsize);
                send(ClientSocket, header, (int)strlen(header), 0);

                // Send Body
                send(ClientSocket, file_content, (int)fsize, 0);
                
                free(file_content);
            }
            fclose(f);
        }
        
        // Shutdown the connection
        iResult = shutdown(ClientSocket, SD_SEND);
        closesocket(ClientSocket);
    }

    closesocket(ListenSocket);
    WSACleanup();

    return 0;
}