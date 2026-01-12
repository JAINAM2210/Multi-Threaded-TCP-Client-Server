#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <arpa/inet.h>
#include <unistd.h>

#define PORT 9999

using namespace std;

int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "Usage: ./client <client_number>" << endl;
        return -1;
    }
    
    int client_number = stoi(argv[1]);
    
    int sock = 0;
    struct sockaddr_in serv_addr;
    
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        cerr << "Socket creation error" << endl;
        return -1;
    }
    
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    
    if (inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr) <= 0) {
        cerr << "Invalid address / Address not supported" << endl;
        return -1;
    }
    
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        cerr << "Connection Failed" << endl;
        return -1;
    }
    
    while(1) {
        string message = "Client " + to_string(client_number) + "\n";
        send(sock, message.c_str(), message.size(), 0);
        cout << "[SENT]: " << message;
        
        char buffer[1024] = {0};
        ssize_t valread = recv(sock, buffer, sizeof(buffer) - 1, 0);
        if (valread <= 0) break;
        buffer[valread] = '\0';
        
        cout << "[RESPONSE]: " << buffer;
        
        this_thread::sleep_for(chrono::seconds(2));
    }
    
    close(sock);
    return 0;
}

