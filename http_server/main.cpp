#include <iostream>
#include <string>
#include <vector>
#include <queue>
#include <functional>

// --- Windows Specific Includes ---
#include <winsock2.h>
#include <ws2tcpip.h>

// --- C++ Standard Library Threading Includes ---
// These headers are essential for std::thread, std::mutex, etc.
// The errors you're seeing often point to a toolchain issue where these
// standard components are not being correctly processed.
#include <thread>
#include <mutex>
#include <condition_variable>

// Link with the Ws2_32.lib library
#pragma comment(lib, "Ws2_32.lib")

// --- Configuration ---
const int PORT = 8080;
const int THREAD_POOL_SIZE = 16;
const int BUFFER_SIZE = 1024;
const int MAX_CONNECTIONS = 100;

// --- Forward Declaration ---
class ThreadPool;

// --- Global Thread-Safe Queue for Client Sockets ---
std::queue<SOCKET> client_sockets_queue;
std::mutex queue_mutex;
std::condition_variable condition;

// =================================================================================
// SECTION: Error Handling
// =================================================================================
void print_error(const char* message) {
    std::cerr << message << " with error code: " << WSAGetLastError() << std::endl;
}

// =================================================================================
// SECTION: Request Handler
// =================================================================================
void handle_request(SOCKET client_socket) {
    char buffer[BUFFER_SIZE] = {0};
    // Read the incoming request
    int bytes_read = recv(client_socket, buffer, BUFFER_SIZE - 1, 0);
    if (bytes_read > 0) {
        // Simple request logging
        // std::cout << "Thread " << std::this_thread::get_id() << " handling request:\n" << buffer << std::endl;

        // In a real server, you would parse the request here.
        // For this example, we always return the same 200 OK response.
        std::string http_response =
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/html\r\n"
            "Content-Length: 151\r\n"
            "Connection: keep-alive\r\n\r\n"
            "<!DOCTYPE html>"
            "<html>"
            "<head><title>C++ Server</title></head>"
            "<body>"
            "<h1>Hello, World!</h1>"
            "<p>This is a response from the high-performance C++ HTTP server.</p>"
            "</body>"
            "</html>";

        // Send the response
        send(client_socket, http_response.c_str(), http_response.length(), 0);
    } else if (bytes_read == 0) {
        std::cout << "Client disconnected." << std::endl;
    } else {
        print_error("recv failed");
    }

    // Close the connection
    closesocket(client_socket);
}


// =================================================================================
// SECTION: Thread Pool
// =================================================================================
class ThreadPool {
public:
    ThreadPool(size_t num_threads) {
        for (size_t i = 0; i < num_threads; ++i) {
            workers.emplace_back(worker_thread);
        }
    }

    ~ThreadPool() {
        // For a graceful shutdown, we'd signal threads to stop and join them.
    }

private:
    static void worker_thread() {
        while (true) {
            SOCKET client_socket;
            {
                std::unique_lock<std::mutex> lock(queue_mutex);
                condition.wait(lock, [] { return !client_sockets_queue.empty(); });
                client_socket = client_sockets_queue.front();
                client_sockets_queue.pop();
            }
            handle_request(client_socket);
        }
    }

    std::vector<std::thread> workers;
};


// =================================================================================
// SECTION: Main Server Logic
// =================================================================================
int main() {
    // --- Initialize Winsock ---
    WSADATA wsaData;
    int wsa_result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (wsa_result != 0) {
        std::cerr << "WSAStartup failed: " << wsa_result << std::endl;
        return 1;
    }

    SOCKET server_fd = INVALID_SOCKET;
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    // --- Create Socket ---
    server_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server_fd == INVALID_SOCKET) {
        print_error("socket creation failed");
        WSACleanup();
        return 1;
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    // --- Bind Socket to Port ---
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) == SOCKET_ERROR) {
        print_error("bind failed");
        closesocket(server_fd);
        WSACleanup();
        return 1;
    }

    // --- Listen for Connections ---
    if (listen(server_fd, MAX_CONNECTIONS) == SOCKET_ERROR) {
        print_error("listen failed");
        closesocket(server_fd);
        WSACleanup();
        return 1;
    }

    std::cout << "--- C++ HTTP Server Started (Windows Version) ---" << std::endl;
    std::cout << "Listening on port " << PORT << std::endl;
    std::cout << "Using " << THREAD_POOL_SIZE << " worker threads." << std::endl;

    ThreadPool pool(THREAD_POOL_SIZE);

    // --- Main Accept Loop ---
    while (true) {
        SOCKET new_socket = accept(server_fd, (struct sockaddr *)&address, &addrlen);
        if (new_socket == INVALID_SOCKET) {
            print_error("accept failed");
            continue;
        }

        {
            std::lock_guard<std::mutex> lock(queue_mutex);
            client_sockets_queue.push(new_socket);
        }
        condition.notify_one();
    }

    // --- Cleanup ---
    closesocket(server_fd);
    WSACleanup();

    return 0;
}

