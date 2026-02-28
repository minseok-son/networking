#include <iostream>
#include <sys/socket.h>
#include <sys/epoll.h>
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <cstring>

#define MAX_EVENTS 10
#define READ_BUFFER 1024

int main() {
    int listen_fd, conn_fd, nfds, epoll_fd;
    struct epoll_event ev, events[MAX_EVENTS];

    // 1. Create and configure the Listening Socket
    listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    
    // Pro-tip: Allow immediate reuse of the port after restart
    int opt = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(6379);

    if (bind(listen_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        return 1;
    }

    listen(listen_fd, SOMAXCONN);

    // 2. Create epoll instance
    epoll_fd = epoll_create1(0);
    if (epoll_fd == -1) { perror("epoll_create1"); return 1; }

    // Add listener to epoll
    ev.events = EPOLLIN; // Listener is usually Level-Triggered for simplicity
    ev.data.fd = listen_fd;
    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, listen_fd, &ev);

    std::cout << "Server listening on port 6379..." << std::endl;

    // 3. Main Event Loop
    while (true) {
        nfds = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);

        for (int i = 0; i < nfds; ++i) {
            if (events[i].data.fd == listen_fd) {
                // NEW CONNECTION
                socklen_t addrlen = sizeof(address);
                conn_fd = accept4(listen_fd, (struct sockaddr*)&address, &addrlen, SOCK_NONBLOCK);
                
                if (conn_fd == -1) {
                    perror("accept4");
                    continue;
                }

                // Register the NEW client socket with Edge-Triggered mode
                ev.events = EPOLLIN | EPOLLET; 
                ev.data.fd = conn_fd;
                epoll_ctl(epoll_fd, EPOLL_CTL_ADD, conn_fd, &ev);
                std::cout << "New client connected: FD " << conn_fd << std::endl;

            } else {
                // EXISTING CLIENT SENT DATA
                int client_fd = events[i].data.fd;
                char buffer[READ_BUFFER];
                
                // Since we use EPOLLET, we MUST read until EAGAIN
                while (true) {
                    ssize_t bytes_read = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
                    
                    if (bytes_read > 0) { 
                        buffer[bytes_read] = '\0';
                        std::cout << "Data from FD " << client_fd << ": " << buffer << std::endl;
                        // Echo back to client
                        send(client_fd, buffer, bytes_read, 0);
                    } 
                    else if (bytes_read == 0) {
                        // Client closed connection
                        std::cout << "Client FD " << client_fd << " disconnected." << std::endl;
                        epoll_ctl(epoll_fd, EPOLL_CTL_DEL, client_fd, NULL);
                        close(client_fd);
                        break;
                    } 
                    else {
                        if (errno == EAGAIN || errno == EWOULDBLOCK) {
                            // Buffer is empty! We are done for now.
                            break;
                        } else {
                            perror("recv error");
                            close(client_fd);
                            break;
                        }
                    }
                }
            }
        }
    }
    close(listen_fd);
    return 0;
}