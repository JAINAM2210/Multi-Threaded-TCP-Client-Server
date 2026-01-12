#include <iostream>
#include <thread>
#include <string>
#include <mutex>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sstream>

#define PORT 9999

using namespace std;

mutex cout_mutex;

void handle_client(int client_socket, int client_id) {
    {
        lock_guard<mutex> lock(cout_mutex);
        cout << "[NEW CONNECTION] Client " << client_id << " connected." << endl;
    }
    
    char buffer[1024];
    while (true) {
        ssize_t bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
        if (bytes_received <= 0) break;
        buffer[bytes_received] = '\0';
        
        string data(buffer);
        {
            lock_guard<mutex> lock(cout_mutex);
            cout << "[RECEIVED from Client]: " << data << endl;
        }
        
        // Expect data format: "Client <num>"
        string client_label;
        int client_number;
        istringstream iss(data);
        if (!(iss >> client_label >> client_number) || client_label != "Client") {
            string err = "Error: Send format: client <num>\n";
            send(client_socket, err.c_str(), err.size(), 0);
            continue;
        }
        
        // Reply hello message
        string response = "Hello from Server to Client " + to_string(client_number) + "\n";
        send(client_socket, response.c_str(), response.size(), 0);
    }
    
    {
        lock_guard<mutex> lock(cout_mutex);
        cout << "[DISCONNECTED] Client " << client_id << " disconnected." << endl;
    }
    close(client_socket);
}

int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }
    
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
    
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }
    
    if (listen(server_fd, 5) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }
    
    cout << "[STARTED] Server is listening on port " << PORT << endl;
    
    int client_count = 0;
    
    while (true) {
        new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
        if (new_socket < 0) {
            perror("accept");
            continue;
        }
        client_count++;
        thread(handle_client, new_socket, client_count).detach();
    }
    
    close(server_fd);
    return 0;
}

