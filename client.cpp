#include <iostream>
#include <string>
#include <thread>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

// --- ФУНКЦИИ КОНВЕРТАЦИИ КОДИРОВОК ---

// Конвертирует UTF-8 (внутренний формат) в CP866 (консоль Windows)
string utf8_to_console(const string& utf8_str) {
    if (utf8_str.empty()) return "";
    
    // UTF-8 -> UTF-16
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), -1, NULL, 0);
    wstring wstr(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), -1, &wstr[0], size_needed);

    // UTF-16 -> CP866
    size_needed = WideCharToMultiByte(866, 0, wstr.c_str(), -1, NULL, 0, NULL, NULL);
    string str(size_needed, 0);
    WideCharToMultiByte(866, 0, wstr.c_str(), -1, &str[0], size_needed, NULL, NULL);
    
    // Убираем лишний ноль в конце, если он добавился
    if (!str.empty() && str.back() == '\0') str.pop_back();
    return str;
}

// Конвертирует CP866 (ввод с клавиатуры) в UTF-8 (для отправки в сеть)
string console_to_utf8(const string& console_str) {
    if (console_str.empty()) return "";

    // CP866 -> UTF-16
    int size_needed = MultiByteToWideChar(866, 0, console_str.c_str(), -1, NULL, 0);
    wstring wstr(size_needed, 0);
    MultiByteToWideChar(866, 0, console_str.c_str(), -1, &wstr[0], size_needed);

    // UTF-16 -> UTF-8
    size_needed = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, NULL, 0, NULL, NULL);
    string str(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, &str[0], size_needed, NULL, NULL);

    if (!str.empty() && str.back() == '\0') str.pop_back();
    return str;
}
// -----------------------------------

void receive_messages(SOCKET sock) {
    char buffer[1024];
    while (true) {
        int bytes = recv(sock, buffer, sizeof(buffer), 0);
        if (bytes <= 0) break;
        
        buffer[bytes] = '\0';
        string msg_utf8(buffer);
        
        // Конвертируем перед выводом в консоль
        string msg_console = utf8_to_console(msg_utf8);
        cout << "\n" << msg_console << "> ";
        cout.flush();
    }
}

int main() {
    // Настраиваем консоль, чтобы она принимала ввод в CP866
    // (По умолчанию в cmd.exe это так и есть, но явно укажем для надежности)
    SetConsoleOutputCP(866);
    SetConsoleCP(866);

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "Ошибка WSAStartup\n";
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(5555);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr); // Localhost

    cout << utf8_to_console("Подключение к серверу...\n");

    if (connect(sock, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        cout << utf8_to_console("Не удалось подключиться к серверу.\n");
        closesocket(sock);
        return 1;
    }

    cout << utf8_to_console("Успешное подключение!\n");

    // Запускаем поток для получения сообщений
    thread recv_thread(receive_messages, sock);

    // Основной цикл отправки сообщений
    string input_line;
    while (true) {
        cout << "> ";
        getline(cin, input_line);

        if (input_line.empty()) continue;
        if (input_line == "exit" || input_line == "выход") break;

        // Конвертируем ввод из CP866 в UTF-8 перед отправкой
        string utf8_msg = console_to_utf8(input_line);
        utf8_msg += "\n"; // Добавляем перенос строки для сервера

        send(sock, utf8_msg.c_str(), utf8_msg.length(), 0);
    }

    closesocket(sock);
    WSACleanup();
    recv_thread.join();
    return 0;
}