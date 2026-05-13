#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")

#define PORT 3000
#define BUFFER_SIZE 65536
#define REQUEST_BUFFER_SIZE (2 * 1024 * 1024)

char html_content[100000];
int sessions_count = 0;
int total_time = 0;
int best_time = 0;

void load_html() {
    FILE *f = fopen("index.html", "rb");
    if (!f) {
        strcpy(html_content, "<h1>404 - index.html not found</h1>");
        return;
    }
    int n = fread(html_content, 1, 99999, f);
    html_content[n] = 0;
    fclose(f);
}

void send_response(SOCKET client, const char *header, const char *body) {
    send(client, header, strlen(header), 0);
    send(client, "\r\n\r\n", 4, 0);
    send(client, body, strlen(body), 0);
}

void url_decode(char *dst, const char *src) {
    char a, b;
    while (*src) {
        if (*src == '%' && (a = src[1]) && (b = src[2])) {
            char hex[3] = {a, b, 0};
            *dst++ = (char)strtol(hex, NULL, 16);
            src += 3;
        } else if (*src == '+') {
            *dst++ = ' ';
            src++;
        } else {
            *dst++ = *src++;
        }
    }
    *dst = 0;
}

char *get_form_value_alloc(const char *body, const char *key) {
    int key_len = strlen(key);
    const char *p = body;

    while (p && *p) {
        if (strncmp(p, key, key_len) == 0 && p[key_len] == '=') {
            p += key_len + 1;
            const char *end = strchr(p, '&');
            int len = end ? (int)(end - p) : (int)strlen(p);
            char *encoded = (char*)malloc(len + 1);
            char *decoded = (char*)malloc(len + 1);
            if (!encoded || !decoded) {
                if (encoded) free(encoded);
                if (decoded) free(decoded);
                return NULL;
            }
            strncpy(encoded, p, len);
            encoded[len] = 0;
            url_decode(decoded, encoded);
            free(encoded);
            return decoded;
        }
        p = strchr(p, '&');
        if (p) p++;
    }

    return NULL;
}

int get_form_value(const char *body, const char *key, char *out, int out_size) {
    int key_len = strlen(key);
    const char *p = body;

    while (p && *p) {
        if (strncmp(p, key, key_len) == 0 && p[key_len] == '=') {
            p += key_len + 1;
            const char *end = strchr(p, '&');
            int len = end ? (int)(end - p) : (int)strlen(p);
            char encoded[BUFFER_SIZE];
            if (len >= BUFFER_SIZE) len = BUFFER_SIZE - 1;
            strncpy(encoded, p, len);
            encoded[len] = 0;
            url_decode(out, encoded);
            out[out_size - 1] = 0;
            return 1;
        }
        p = strchr(p, '&');
        if (p) p++;
    }

    out[0] = 0;
    return 0;
}

void safe_filename(char *name) {
    for (int i = 0; name[i]; i++) {
        char c = name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.')) {
            name[i] = '_';
        }
    }
}

void clean_account_field(char *text) {
    for (int i = 0; text[i]; i++) {
        char c = text[i];
        if (c == '\t' || c == '\r' || c == '\n' || c == '"' || c == '\\') {
            text[i] = ' ';
        }
    }
}

void send_json(SOCKET client, const char *json) {
    char header[256];
    sprintf(header,
        "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nAccess-Control-Allow-Origin: *\r\nContent-Length: %d",
        (int)strlen(json));
    send_response(client, header, json);
}

void send_json_error(SOCKET client, const char *message) {
    char json[256];
    sprintf(json, "{\"ok\":false,\"message\":\"%s\"}", message);
    send_json(client, json);
}

void json_escape(const char *input, char *output, int output_size) {
    int j = 0;
    for (int i = 0; input[i] && j < output_size - 1; i++) {
        char c = input[i];
        if ((c == '"' || c == '\\') && j < output_size - 2) {
            output[j++] = '\\';
            output[j++] = c;
        } else if (c == '\n' && j < output_size - 2) {
            output[j++] = '\\';
            output[j++] = 'n';
        } else if (c == '\r') {
            continue;
        } else {
            output[j++] = c;
        }
    }
    output[j] = 0;
}

void read_file_text(const char *filename, char *output, int output_size) {
    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        output[0] = 0;
        return;
    }

    int n = fread(output, 1, output_size - 1, fp);
    output[n] = 0;
    fclose(fp);
}

void handle_outputs(SOCKET client) {
    char server_out[8192], server_err[8192], tunnel_out[8192], tunnel_err[8192], cloud_out[8192], cloud_err[8192];
    char esc_server_out[16384], esc_server_err[16384], esc_tunnel_out[16384], esc_tunnel_err[16384], esc_cloud_out[16384], esc_cloud_err[16384];
    char json[98304];

    read_file_text("output\\server_stdout.txt", server_out, sizeof(server_out));
    read_file_text("output\\server_stderr.txt", server_err, sizeof(server_err));
    read_file_text("output\\tunnel_stdout.txt", tunnel_out, sizeof(tunnel_out));
    read_file_text("output\\tunnel_stderr.txt", tunnel_err, sizeof(tunnel_err));
    read_file_text("output\\cloudflared_stdout.txt", cloud_out, sizeof(cloud_out));
    read_file_text("output\\cloudflared_stderr.txt", cloud_err, sizeof(cloud_err));

    json_escape(server_out, esc_server_out, sizeof(esc_server_out));
    json_escape(server_err, esc_server_err, sizeof(esc_server_err));
    json_escape(tunnel_out, esc_tunnel_out, sizeof(esc_tunnel_out));
    json_escape(tunnel_err, esc_tunnel_err, sizeof(esc_tunnel_err));
    json_escape(cloud_out, esc_cloud_out, sizeof(esc_cloud_out));
    json_escape(cloud_err, esc_cloud_err, sizeof(esc_cloud_err));

    sprintf(json,
        "{\"server\":{\"stdout\":\"%s\",\"stderr\":\"%s\"},"
        "\"tunnel\":{\"stdout\":\"%s\",\"stderr\":\"%s\"},"
        "\"cloudflared\":{\"stdout\":\"%s\",\"stderr\":\"%s\"}}",
        esc_server_out, esc_server_err, esc_tunnel_out, esc_tunnel_err, esc_cloud_out, esc_cloud_err);
    send_json(client, json);
}

int find_account(const char *username, char *password, int password_size, char *full_name, int full_name_size) {
    FILE *fp = fopen("accounts.txt", "r");
    if (!fp) return 0;

    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        char stored_user[64] = "";
        char stored_pass[64] = "";
        char stored_name[256] = "";
        char *p1 = strchr(line, '\t');
        if (!p1) continue;
        *p1 = 0;
        char *p2 = strchr(p1 + 1, '\t');
        if (!p2) continue;
        *p2 = 0;

        strncpy(stored_user, line, sizeof(stored_user) - 1);
        strncpy(stored_pass, p1 + 1, sizeof(stored_pass) - 1);
        strncpy(stored_name, p2 + 1, sizeof(stored_name) - 1);
        stored_name[strcspn(stored_name, "\r\n")] = 0;

        if (strcmp(stored_user, username) == 0) {
            strncpy(password, stored_pass, password_size - 1);
            password[password_size - 1] = 0;
            strncpy(full_name, stored_name, full_name_size - 1);
            full_name[full_name_size - 1] = 0;
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

void handle_register(SOCKET client, const char *request) {
    char *body = strstr((char*)request, "\r\n\r\n");
    if (!body) {
        send_json_error(client, "Bad request");
        return;
    }
    body += 4;

    char username[64], password[64], full_name[256];
    char existing_password[64], existing_name[256];
    get_form_value(body, "username", username, sizeof(username));
    get_form_value(body, "password", password, sizeof(password));
    get_form_value(body, "fullName", full_name, sizeof(full_name));

    clean_account_field(username);
    clean_account_field(password);
    clean_account_field(full_name);
    safe_filename(username);

    if (username[0] == 0 || password[0] == 0) {
        send_json_error(client, "Username and password are required");
        return;
    }

    if (find_account(username, existing_password, sizeof(existing_password), existing_name, sizeof(existing_name))) {
        send_json_error(client, "That username is already taken");
        return;
    }

    FILE *fp = fopen("accounts.txt", "a");
    if (!fp) {
        send_json_error(client, "Could not save account");
        return;
    }

    fprintf(fp, "%s\t%s\t%s\n", username, password, full_name);
    fclose(fp);

    char json[512];
    sprintf(json, "{\"ok\":true,\"username\":\"%s\",\"fullName\":\"%s\"}", username, full_name);
    send_json(client, json);
}

void handle_login(SOCKET client, const char *request) {
    char *body = strstr((char*)request, "\r\n\r\n");
    if (!body) {
        send_json_error(client, "Bad request");
        return;
    }
    body += 4;

    char username[64], password[64], stored_password[64], full_name[256];
    get_form_value(body, "username", username, sizeof(username));
    get_form_value(body, "password", password, sizeof(password));

    clean_account_field(username);
    clean_account_field(password);
    safe_filename(username);

    if (!find_account(username, stored_password, sizeof(stored_password), full_name, sizeof(full_name)) ||
        strcmp(password, stored_password) != 0) {
        send_json_error(client, "Wrong username or password");
        return;
    }

    char json[512];
    sprintf(json, "{\"ok\":true,\"username\":\"%s\",\"fullName\":\"%s\"}", username, full_name);
    send_json(client, json);
}

int base64_value(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

int decode_base64(const char *input, unsigned char *output) {
    int out_len = 0;
    int val = 0;
    int valb = -8;

    for (int i = 0; input[i]; i++) {
        char c = input[i];
        if (c == '=') break;
        int d = base64_value(c);
        if (d == -1) continue;
        val = (val << 6) + d;
        valb += 6;
        if (valb >= 0) {
            output[out_len++] = (unsigned char)((val >> valb) & 0xFF);
            valb -= 8;
        }
    }

    return out_len;
}

void save_text_file(SOCKET client, const char *request) {
    char *body = strstr((char*)request, "\r\n\r\n");
    if (!body) {
        send_response(client, "HTTP/1.1 400 Bad Request\r\nContent-Type: text/plain\r\nContent-Length: 11", "Bad Request");
        return;
    }
    body += 4;

    char username[64], kind[32], content[BUFFER_SIZE];
    get_form_value(body, "username", username, sizeof(username));
    get_form_value(body, "kind", kind, sizeof(kind));
    get_form_value(body, "content", content, sizeof(content));

    if (username[0] == 0 || content[0] == 0) {
        send_response(client, "HTTP/1.1 400 Bad Request\r\nContent-Type: text/plain\r\nContent-Length: 11", "Bad Request");
        return;
    }

    safe_filename(username);
    char filename[128];
    if (strcmp(kind, "weekly") == 0)
        sprintf(filename, "%s_smart_study_duration_recorder_weekly_report.txt", username);
    else
        sprintf(filename, "%s_smart_study_duration_recorder_records.txt", username);

    FILE *fp = fopen(filename, "w");
    if (!fp) {
        send_response(client, "HTTP/1.1 500 Internal Server Error\r\nContent-Type: text/plain\r\nContent-Length: 10", "Save Error");
        return;
    }

    fputs(content, fp);
    fclose(fp);

    printf("[FILE] Saved %s\n", filename);
    send_response(client, "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nAccess-Control-Allow-Origin: *\r\nContent-Length: 2", "OK");
}

void save_sound_file(SOCKET client, const char *request) {
    char *body = strstr((char*)request, "\r\n\r\n");
    if (!body) {
        send_response(client, "HTTP/1.1 400 Bad Request\r\nContent-Type: text/plain\r\nContent-Length: 11", "Bad Request");
        return;
    }
    body += 4;

    char *name = get_form_value_alloc(body, "name");
    char *data = get_form_value_alloc(body, "data");
    if (!name || !data || name[0] == 0 || data[0] == 0) {
        if (name) free(name);
        if (data) free(data);
        send_response(client, "HTTP/1.1 400 Bad Request\r\nContent-Type: text/plain\r\nContent-Length: 11", "Bad Request");
        return;
    }

    safe_filename(name);
    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0 || strstr(name, "..")) {
        free(name);
        free(data);
        send_response(client, "HTTP/1.1 400 Bad Request\r\nContent-Type: text/plain\r\nContent-Length: 11", "Bad Request");
        return;
    }

    int data_len = strlen(data);
    unsigned char *decoded = (unsigned char*)malloc((data_len * 3 / 4) + 4);
    if (!decoded) {
        free(name);
        free(data);
        send_response(client, "HTTP/1.1 500 Internal Server Error\r\nContent-Type: text/plain\r\nContent-Length: 10", "Save Error");
        return;
    }

    int decoded_len = decode_base64(data, decoded);
    CreateDirectoryA("sounds", NULL);

    char filename[256];
    sprintf(filename, "sounds\\%s", name);
    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        free(name);
        free(data);
        free(decoded);
        send_response(client, "HTTP/1.1 500 Internal Server Error\r\nContent-Type: text/plain\r\nContent-Length: 10", "Save Error");
        return;
    }

    fwrite(decoded, 1, decoded_len, fp);
    fclose(fp);

    printf("[FILE] Saved %s\n", filename);
    free(name);
    free(data);
    free(decoded);
    send_response(client, "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nAccess-Control-Allow-Origin: *\r\nContent-Length: 2", "OK");
}

void session_filename(char *username, char *filename, int filename_size) {
    (void)filename_size;
    safe_filename(username);
    sprintf(filename, "sessions_%s.json", username);
}

void handle_get_user_sessions(SOCKET client, const char *path) {
    char username[64] = "";
    const char *q = strstr(path, "username=");
    if (q) {
        q += 9;
        int len = 0;
        while (q[len] && q[len] != '&' && len < (int)sizeof(username) - 1) len++;
        char encoded[128];
        strncpy(encoded, q, len);
        encoded[len] = 0;
        url_decode(username, encoded);
    }

    if (username[0] == 0) {
        send_json(client, "[]");
        return;
    }

    char filename[128];
    session_filename(username, filename, sizeof(filename));
    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        send_json(client, "[]");
        return;
    }

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (size < 0 || size > REQUEST_BUFFER_SIZE - 1) {
        fclose(fp);
        send_json(client, "[]");
        return;
    }

    char *content = (char*)malloc(size + 1);
    if (!content) {
        fclose(fp);
        send_json(client, "[]");
        return;
    }

    fread(content, 1, size, fp);
    content[size] = 0;
    fclose(fp);
    send_json(client, content[0] ? content : "[]");
    free(content);
}

void handle_save_user_sessions(SOCKET client, const char *request) {
    char *body = strstr((char*)request, "\r\n\r\n");
    if (!body) {
        send_json_error(client, "Bad request");
        return;
    }
    body += 4;

    char username[64];
    char *content = get_form_value_alloc(body, "content");
    get_form_value(body, "username", username, sizeof(username));

    if (username[0] == 0 || !content) {
        if (content) free(content);
        send_json_error(client, "Missing sessions");
        return;
    }

    char filename[128];
    session_filename(username, filename, sizeof(filename));
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        free(content);
        send_json_error(client, "Could not save sessions");
        return;
    }

    fputs(content, fp);
    fclose(fp);
    free(content);
    send_json(client, "{\"ok\":true}");
}

void handle_request(SOCKET client, char *request) {
    char method[10], path[100];
    sscanf(request, "%s %s", method, path);
    
    if (strcmp(method, "GET") == 0) {
        if (strcmp(path, "/") == 0 || strcmp(path, "/index.html") == 0) {
            char header[256];
            sprintf(header, "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: %d", (int)strlen(html_content));
            send_response(client, header, html_content);
        }
        else if (strcmp(path, "/api/sessions") == 0) {
            char json[512];
            sprintf(json, 
                "{\"sessions\":%d,\"totalToday\":%d,\"best\":%d,\"logs\":[]}", 
                sessions_count, total_time, best_time);
            char header[256];
            sprintf(header, 
                "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nAccess-Control-Allow-Origin: *\r\nContent-Length: %d", 
                (int)strlen(json));
            send_response(client, header, json);
        }
        else if (strncmp(path, "/api/user-sessions", 18) == 0) {
            handle_get_user_sessions(client, path);
        }
        else if (strcmp(path, "/api/outputs") == 0) {
            handle_outputs(client);
        }
        else {
            send_response(client, "HTTP/1.1 404 Not Found\r\nContent-Type: text/html", 
                         "<h1>404 Not Found</h1>");
        }
    }
    else if (strcmp(method, "POST") == 0) {
        if (strcmp(path, "/api/sessions") == 0) {
            sessions_count++;
            char json[512];
            sprintf(json, 
                "{\"sessions\":%d,\"totalToday\":%d,\"best\":%d,\"logs\":[]}", 
                sessions_count, total_time, best_time);
            char header[256];
            sprintf(header, 
                "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nAccess-Control-Allow-Origin: *\r\nContent-Length: %d", 
                (int)strlen(json));
            send_response(client, header, json);
        }
        else if (strcmp(path, "/api/save-file") == 0) {
            save_text_file(client, request);
        }
        else if (strcmp(path, "/api/save-sound") == 0) {
            save_sound_file(client, request);
        }
        else if (strcmp(path, "/api/register") == 0) {
            handle_register(client, request);
        }
        else if (strcmp(path, "/api/login") == 0) {
            handle_login(client, request);
        }
        else if (strcmp(path, "/api/user-sessions") == 0) {
            handle_save_user_sessions(client, request);
        }
        else {
            send_response(client, "HTTP/1.1 404 Not Found\r\nContent-Type: text/html",
                         "<h1>404 Not Found</h1>");
        }
    }
    else if (strcmp(method, "OPTIONS") == 0) {
        send_response(client, 
            "HTTP/1.1 200 OK\r\nAccess-Control-Allow-Origin: *\r\nAccess-Control-Allow-Methods: GET, POST, OPTIONS\r\nContent-Length: 0", 
            "");
    }
}

int main() {
    WSADATA wsa_data;
    SOCKET listen_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    static char buffer[REQUEST_BUFFER_SIZE];
    
    printf("======================================\n");
    printf("  Smart Study Duration Recorder Server Starting...\n");
    printf("======================================\n\n");
    fflush(stdout);
    
    load_html();
    printf("[OK] HTML loaded\n\n");
    fflush(stdout);
    
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
        printf("[ERROR] WSAStartup failed: %d\n", WSAGetLastError());
        fflush(stdout);
        return 1;
    }
    
    listen_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_socket == INVALID_SOCKET) {
        printf("[ERROR] socket() failed: %d\n", WSAGetLastError());
        fflush(stdout);
        WSACleanup();
        return 1;
    }

    int opt = 1;
    setsockopt(listen_socket, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
    
    memset(&server_addr, 0, sizeof(server_addr));
    memset(&client_addr, 0, sizeof(client_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(PORT);
    
    if (bind(listen_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        printf("[ERROR] bind() failed: %d\n", WSAGetLastError());
        printf("[HELP] Port %d may already be in use. Close old server windows and try again.\n", PORT);
        fflush(stdout);
        closesocket(listen_socket);
        WSACleanup();
        return 1;
    }
    
    if (listen(listen_socket, 5) == SOCKET_ERROR) {
        printf("[ERROR] listen() failed: %d\n", WSAGetLastError());
        fflush(stdout);
        closesocket(listen_socket);
        WSACleanup();
        return 1;
    }
    
    printf("[SERVER] Listening on http://localhost:%d\n", PORT);
    printf("[SERVER] Other devices on the same Wi-Fi can use http://YOUR_PC_IP:%d\n", PORT);
    printf("[SERVER] Example: http://192.168.29.137:%d\n", PORT);
    printf("[SERVER] Open your browser now!\n\n");
    fflush(stdout);
    
    while (1) {
        int addr_len = sizeof(client_addr);
        client_socket = accept(listen_socket, (struct sockaddr*)&client_addr, &addr_len);
        if (client_socket == INVALID_SOCKET) {
            printf("[ERROR] accept() failed: %d\n", WSAGetLastError());
            fflush(stdout);
            continue;
        }
        
        int n = recv(client_socket, buffer, REQUEST_BUFFER_SIZE - 1, 0);
        if (n > 0) {
            buffer[n] = 0;

            char *content_len_pos = strstr(buffer, "Content-Length:");
            char *body_pos = strstr(buffer, "\r\n\r\n");
            if (content_len_pos && body_pos) {
                int content_len = atoi(content_len_pos + 15);
                int header_len = (int)(body_pos + 4 - buffer);
                int total_needed = header_len + content_len;
                while (n < total_needed && n < REQUEST_BUFFER_SIZE - 1) {
                    int more = recv(client_socket, buffer + n, REQUEST_BUFFER_SIZE - 1 - n, 0);
                    if (more <= 0) break;
                    n += more;
                    buffer[n] = 0;
                }
            }
            
            char method[10], path[100];
            sscanf(buffer, "%s %s", method, path);
            printf("[%s] %s\n", method, path);
            fflush(stdout);
            
            handle_request(client_socket, buffer);
        }
        
        closesocket(client_socket);
    }
    
    closesocket(listen_socket);
    WSACleanup();
    return 0;
}
