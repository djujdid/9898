#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <sys/select.h>
#include <signal.h>
#include <errno.h>
#define server_ip "192.168.184.128"
#define server_port 8080
#define max_client 1024

int client_io_array[max_client];
int maxfd;
void init_client_array()
{
	    for(int i = 0; i < max_client; i++)
			    {
				client_io_array[i] = -1;
							    }
}
void add_client(int fd)
{
    for(int i = 0; i < max_client; i++)
    {
        if(client_io_array[i] == -1)
        {
            client_io_array[i] = fd;
            if(fd > maxfd)
            {
                maxfd = fd;
            }
            return;
        }
    }
    printf("client array full!\n");
}

void del_client(int fd)
{
    for(int i = 0; i < max_client; i++)
    {
        if(client_io_array[i] == fd)
        {
            close(fd);
            client_io_array[i] = -1;
            return;
        }
    }
}

void fill_set(fd_set *set)
{
    bzero(set, sizeof(fd_set));  
    for(int i = 0; i < max_client; i++)
    {
        if(client_io_array[i] != -1)
        {
            FD_SET(client_io_array[i], set);
        }
    }
}
int main()
{
    int server_sock;
    struct sockaddr_in server_addr;
    socklen_t addrlen = sizeof(server_addr);

    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if(server_sock < 0)
    {
        perror("socket");
        exit(1);
    }

    bzero(&server_addr, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(server_port);
    inet_pton(AF_INET, server_ip, &server_addr.sin_addr);

    bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr));
    listen(server_sock, 5);

    init_client_array();
    add_client(server_sock);
    maxfd = server_sock;

    printf("server start, port: %d\n", server_port);

    while(1)
    {
        fd_set oset;
        fill_set(&oset);

        int readynum = select(maxfd + 1, &oset, NULL, NULL, NULL);
        if(readynum < 0)
        {
            perror("select");
            continue;
        }

        if(FD_ISSET(server_sock, &oset))
        {
            int newfd = accept(server_sock,
                               (struct sockaddr *)&server_addr,
                               &addrlen);
            if(newfd < 0)
            {
                perror("accept");
                continue;
            }
            printf("new client fd: %d\n", newfd);
            add_client(newfd);
        }

        for(int i = 0; i < max_client; i++)
        {
            int fd = client_io_array[i];
            if(fd == -1) continue;
            if(fd == server_sock) continue;

            if(FD_ISSET(fd, &oset))
            {
                char buf[256];
                int ret = recv(fd, buf, sizeof(buf)-1, 0);
                if(ret <= 0)
                {
                    printf("client %d close\n", fd);
                    del_client(fd);
                    continue;
                }
                buf[ret] = '\0';
                printf("client %d: %s\n", fd, buf);
            }
        }
    }

    close(server_sock);
    return 0;
}
