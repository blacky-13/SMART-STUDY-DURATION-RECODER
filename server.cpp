#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <windows.h>
#include <fstream>
#include <sstream>
#include <string>

#pragma comment(lib, "ws2_32.lib")

#define MAX_SESSIONS 100
#define PORT 3000

typedef struct {
    char subject[50];
    int duration;
    char timeStr[20];
} SessionLog;

typedef struct {
    int sessions;
    int totalToday;
    int best;
    SessionLog logs[MAX_SESSIONS];
    int logCount;
} SessionData;

SessionData sessionData = {0, 0, 0, {}, 0};

// Simple string replace
std::string replaceAll(std::string str, const std::string& from, const std::string& to) {
    size_t pos = 0;
    while ((pos = str.find(from, pos)) != std::string::npos) {
        str.replace(pos, from.length(), to);
        pos += to.length();
    }
    return str;
}

// HTML file serving
std::string readHtmlFile(const char* filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return "<html><body><h1>404 - File not found</h1></body></html>";
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

// JSON response builder
std::string buildSessionsJson() {
    std::string json = "{\"sessions\":" + std::to_string(sessionData.sessions) + 
                       ",\"totalToday\":" + std::to_string(sessionData.totalToday) + 
                       ",\"best\":" + std::to_string(sessionData.best) + 
                       ",\"logs\":[";
    
    for (int i = 0; i < sessionData.logCount; i++) {
        if (i > 0) json += ",";
        json += "{\"subj\":\"" + std::string(sessionData.logs[i].subject) + 
                "\",\"secs\":" + std::to_string(sessionData.logs[i].duration) + 
                ",\"timeStr\":\"" + std::string(sessionData.logs[i].timeStr) + "\"}";
    }
    
    json += "]}";
    return json;
}

// Read output file
std::string readOutputFile(const char* filename) {
    std::ifstream file(std::string("output/") + filename);
    if (!file.is_open()) {
        return "File not found";
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

// JSON response for outputs
std::string buildOutputsJson() {
    std::string serverOut = readOutputFile("server_stdout.txt");
    std::string serverErr = readOutputFile("server_stderr.txt");
    std::string tunnelOut = readOutputFile("tunnel_stdout.txt");
    std::string tunnelErr = readOutputFile("tunnel_stderr.txt");
    std::string cloudOut = readOutputFile("cloudflared_stdout.txt");
    std::string cloudErr = readOutputFile("cloudflared_stderr.txt");
    
    // Escape for JSON
    serverOut = replaceAll(serverOut, "\"", "\\\"");
    serverOut = replaceAll(serverOut, "\n", "\\n");
    serverOut = replaceAll(serverOut, "\r", "");
    serverErr = replaceAll(serverErr, "\"", "\\\"");
    serverErr = replaceAll(serverErr, "\n", "\\n");
    serverErr = replaceAll(serverErr, "\r", "");
    tunnelOut = replaceAll(tunnelOut, "\"", "\\\"");
    tunnelOut = replaceAll(tunnelOut, "\n", "\\n");
    tunnelOut = replaceAll(tunnelOut, "\r", "");
    tunnelErr = replaceAll(tunnelErr, "\"", "\\\"");
    tunnelErr = replaceAll(tunnelErr, "\n", "\\n");
    tunnelErr = replaceAll(tunnelErr, "\r", "");
    cloudOut = replaceAll(cloudOut, "\"", "\\\"");
    cloudOut = replaceAll(cloudOut, "\n", "\\n");
    cloudOut = replaceAll(cloudOut, "\r", "");
    cloudErr = replaceAll(cloudErr, "\"", "\\\"");
    cloudErr = replaceAll(cloudErr, "\n", "\\n");
    cloudErr = replaceAll(cloudErr, "\r", "");
    
    std::string json = "{\"server\":{\"stdout\":\"" + serverOut + "\",\"stderr\":\"" + serverErr + "\"},";
    json += "\"tunnel\":{\"stdout\":\"" + tunnelOut + "\",\"stderr\":\"" + tunnelErr + "\"},";
    json += "\"cloudflared\":{\"stdout\":\"" + cloudOut + "\",\"stderr\":\"" + cloudErr + "\"}}";
    return json;
}

// Parse POST data
std::string getPostValue(const char* data, const char* key) {
    std::string str(data);
    std::string search = std::string(key) + "=";
    size_t pos = str.find(search);
    if (pos == std::string::npos) return "";
    
    pos += search.length();
    size_t end = str.find("&", pos);
    if (end == std::string::npos) end = str.length();
    
    return str.substr(pos, end - pos);
}

void handlePostSession(const char* postData) {
    std::string subject = getPostValue(postData, "subj");
    int duration = atoi(getPostValue(postData, "secs").c_str());
    
    if (duration >= 5) {
        time_t now = time(NULL);
        struct tm* timeinfo = localtime(&now);
        
        if (sessionData.logCount < MAX_SESSIONS) {
            SessionLog* log = &sessionData.logs[sessionData.logCount];
            strcpy_s(log->subject, sizeof(log->subject), subject.c_str());
            log->duration = duration;
            strftime(log->timeStr, sizeof(log->timeStr), "%H:%M", timeinfo);
            sessionData.logCount++;
        }
        
        sessionData.sessions++;
        sessionData.totalToday += duration;
        if (duration > sessionData.best) {
            sessionData.best = duration;
        }
    }
}

// HTTP request handler
std::string handleRequest(const char* request, const char* postData) {
    char method[16], path[256], protocol[16];
    sscanf_s(request, "%s %s %s", method, sizeof(method), path, sizeof(path), protocol, sizeof(protocol));
    
    std::string response;
    
    // CORS and static file serving
    if (strcmp(method, "GET") == 0) {
        if (strcmp(path, "/") == 0 || strcmp(path, "/index.html") == 0) {
            std::string html = readHtmlFile("index.html");
            response = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: ";
            response += std::to_string(html.length());
            response += "\r\n\r\n";
            response += html;
        } else if (strcmp(path, "/api/sessions") == 0) {
            std::string json = buildSessionsJson();
            response = "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nAccess-Control-Allow-Origin: *\r\nContent-Length: ";
            response += std::to_string(json.length());
            response += "\r\n\r\n";
            response += json;
        } else if (strcmp(path, "/api/outputs") == 0) {
            std::string json = buildOutputsJson();
            response = "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nAccess-Control-Allow-Origin: *\r\nContent-Length: ";
            response += std::to_string(json.length());
            response += "\r\n\r\n";
            response += json;
        } else {
            response = "HTTP/1.1 404 Not Found\r\nContent-Type: text/html\r\nContent-Length: 23\r\n\r\n<html>404 Not Found</html>";
        }
    } else if (strcmp(method, "POST") == 0) {
        if (strcmp(path, "/api/sessions") == 0) {
            handlePostSession(postData);
            std::string json = buildSessionsJson();
            response = "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nAccess-Control-Allow-Origin: *\r\nContent-Length: ";
            response += std::to_string(json.length());
            response += "\r\n\r\n";
            response += json;
        } else {
            response = "HTTP/1.1 404 Not Found\r\nContent-Type: text/html\r\nContent-Length: 23\r\n\r\n<html>404 Not Found</html>";
        }
    } else if (strcmp(method, "OPTIONS") == 0) {
        response = "HTTP/1.1 200 OK\r\nAccess-Control-Allow-Origin: *\r\nAccess-Control-Allow-Methods: GET, POST, OPTIONS\r\nAccess-Control-Allow-Headers: Content-Type\r\nContent-Length: 0\r\n\r\n";
    }
    
    return response;
}

int main() {
    WSADATA wsaData;
    SOCKET listenSocket = INVALID_SOCKET;
    SOCKET clientSocket = INVALID_SOCKET;
    struct sockaddr_in serverAddr, clientAddr;
    int clientAddrLen = sizeof(clientAddr);
    char buffer[4096];
    char postData[2048];
    
    printf("======================================\n");
    printf("  FocusFlow HTTP Server\n");
    printf("  Starting on http://localhost:%d\n", PORT);
    printf("======================================\n\n");
    
    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        printf("ERROR: WSAStartup failed\n");
        return 1;
    }
    
    // Create listening socket
    listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSocket == INVALID_SOCKET) {
        printf("ERROR: socket creation failed\n");
        WSACleanup();
        return 1;
    }
    
    // Set socket options to reuse address
    int reuse = 1;
    if (setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, (const char*)&reuse, sizeof(reuse)) < 0) {
        printf("ERROR: setsockopt failed\n");
    }
    
    // Bind socket
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");
    serverAddr.sin_port = htons(PORT);
    
    if (bind(listenSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        printf("ERROR: bind failed\n");
        closesocket(listenSocket);
        WSACleanup();
        return 1;
    }
    
    // Listen
    if (listen(listenSocket, SOMAXCONN) == SOCKET_ERROR) {
        printf("ERROR: listen failed\n");
        closesocket(listenSocket);
        WSACleanup();
        return 1;
    }
    
    printf("[SERVER] Listening... Open your browser to http://localhost:%d\n\n", PORT);
    
    // Accept connections
    while (1) {
        clientSocket = accept(listenSocket, (struct sockaddr*)&clientAddr, &clientAddrLen);
        if (clientSocket == INVALID_SOCKET) {
            printf("ERROR: accept failed\n");
            continue;
        }
        
        // Receive data
        int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
        if (bytesReceived > 0) {
            buffer[bytesReceived] = '\0';
            
            // Parse request
            char* headerEnd = strstr(buffer, "\r\n\r\n");
            strcpy_s(postData, sizeof(postData), "");
            
            if (headerEnd) {
                strcpy_s(postData, sizeof(postData), headerEnd + 4);
            }
            
            // Log request
            char method[16], path[256];
            sscanf_s(buffer, "%s %s", method, sizeof(method), path, sizeof(path));
            printf("[%s] %s\n", method, path);
            
            // Handle request
            std::string response = handleRequest(buffer, postData);
            send(clientSocket, response.c_str(), response.length(), 0);
        }
        
        closesocket(clientSocket);
    }
    
    // Cleanup
    closesocket(listenSocket);
    WSACleanup();
    return 0;
}
