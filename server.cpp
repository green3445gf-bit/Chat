#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

// Глобальный список клиентов и мьютекс для защиты
vector<SOCKET> clients;
mutex clients_mutex;

// Функция для отправки сообщения всем, кроме отправителя
void broadcast(const string& msg, SOCKET sender) {
    lock_guard<mutex> lock(clients_mutex);
    for (SOCKET client : clients) {
        if (client != sender && client != INVALID_SOCKET) {
            send(client, msg.c_str(), msg.length(), 0);
        }
    }
}

void handle_client(SOCKET client_socket) {
    char buffer[1024];
    string client_name = "Unknown";

    // 1. Запрос имени
    const char* name_req = "Введите ваше имя:\n";
    send(client_socket, name_req, strlen(name_req), 0);
    
    int bytes = recv(client_socket, buffer, sizeof(buffer), 0);
    if (bytes > 0) {
        buffer[bytes] = '\0';
        // Убираем перенос строки если есть
        string temp(buffer);
        if (!temp.empty() && temp.back() == '\n') temp.pop_back();
        if (!temp.empty() && temp.back() == '\r') temp.pop_back();
        client_name = temp;
        
        string welcome = client_name + " присоединился к чату.\n";
        cout << "[SERVER] " << welcome;
        broadcast(welcome, client_socket);
    }

    // 2. Основной цикл общения
    while (true) {
        bytes = recv(client_socket, buffer, sizeof(buffer), 0);
        if (bytes <= 0) break; // Клиент отключился

        buffer[bytes] = '\0';
        string full_msg = "[" + client_name + "]: " + buffer + "\n";
        
        cout << full_msg; // Вывод на консоль сервера
        broadcast(full_msg, client_socket);
    }

    // 3. Отключение
    string leave_msg = client_name + " покинул чат.\n";
    broadcast(leave_msg, client_socket);
    
    lock_guard<mutex> lock(clients_mutex);
    for (auto it = clients.begin(); it != clients.end(); ++it) {
        if (*it == client_socket) {
            clients.erase(it);
            break;
    }
    }
    closesocket(client_socket);
    cout << "[SERVER] Клиент отключен.\n";
}

int main() {
    // Инициализация Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "Ошибка WSAStartup\n";
        return 1;
    }

    SOCKET server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET) {
        cerr << "Ошибка создания сокета\n";
        return 1;
    }

    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY; // Слушаем все интерфейсы
    server_addr.sin_port = htons(5555);       // Порт 5555

    if (bind(server_socket, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        cerr << "Ошибка bind\n";
        return 1;
    }

    listen(server_socket, SOMAXCONN);
    cout << "Сервер запущен на порту 5555...\n";

    while (true) {
        sockaddr_in client_addr;
        int client_addr_size = sizeof(client_addr);
        SOCKET client_socket = accept(server_socket, (sockaddr*)&client_addr, &client_addr_size);

        if (client_socket != INVALID_SOCKET) {
            cout << "[SERVER] Новое подключение.\n";
            lock_guard<mutex> lock(clients_mutex);
            clients.push_back(client_socket);
            thread(handle_client, client_socket).detach();
        }
    }

    closesocket(server_socket);
    WSACleanup();
    return 0;
}