#include "server.h"


/* ************************************************************************* */
/* MAIN                                                                      */
/* ************************************************************************* */

int main(int argc, char** argv)
{
    int server_socket;                 // descriptor of server socket
    struct sockaddr_in server_address; // for naming the server's listening socket
    int yes = 1;


    // ----------------------------------------------------------
    // ignore SIGPIPE, sent when client disconnected
    // ----------------------------------------------------------
    signal(SIGPIPE, SIG_IGN);
    
    // ----------------------------------------------------------
    // create unnamed network socket for server to listen on
    // ----------------------------------------------------------
    if ((server_socket = socket(AF_INET, SOCK_STREAM, 0)) == -1)
    {
        perror("Error creating socket");
        exit(EXIT_FAILURE);
    }
    
    // lose the pesky "Address already in use" error message
    if (setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) == -1) {
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }

    // ----------------------------------------------------------
    // bind the socket
    // ----------------------------------------------------------
    server_address.sin_family      = AF_INET;           // accept IP addresses
    server_address.sin_addr.s_addr = htonl(INADDR_ANY); // accept clients on any interface
    server_address.sin_port        = htons(PORT);       // port to listen on
    
    // binding unnamed socket to a particular port
    if (bind(server_socket, (struct sockaddr *)&server_address, sizeof(server_address)) != 0) 
    {
        perror("Error binding socket");
        exit(EXIT_FAILURE);
    }
    
    // ----------------------------------------------------------
    // listen on the socket
    // ----------------------------------------------------------
    if (listen(server_socket, NUM_CONNECTIONS) != 0)
    {
        perror("Error listening on socket");
        exit(EXIT_FAILURE);
    }
    
    // ----------------------------------------------------------
    // server loop
    // ----------------------------------------------------------
    while (TRUE)
    {
        
        // make separate memory for each client's socket
	int *client_socket = malloc(sizeof(int));

	// accept connection to client
	*client_socket = accept(server_socket, NULL, NULL);

	printf("\nServer with PID %d: accepted client\n", getpid());

        // create thread to handle the client's request
        
        pthread_t thread;
        if (pthread_create(&thread, NULL, handle_client, (void*)client_socket) != 0)
        {
            perror("Error creating thread");
            exit(EXIT_FAILURE);
        }
        
        // detach the thread so that we don't have to wait (join) with it to reclaim memory.
        // memory will be reclaimed when the thread finishes.
        if (pthread_detach(thread) != 0)
        {
            perror("Error detaching thread");
            exit(EXIT_FAILURE);
        }
    }
}


/* ************************************************************************* */
/* handle client                                                             */
/* ************************************************************************* */
void* handle_client(void* arg) 
{
    int client_socket = *((int*)arg);   // the socket connected to the client
    // free the memory used for the client socket
    free(arg);

     // socket for NIST
    int nist_socket;

    // information for NIST server
    struct addrinfo hints;
    struct addrinfo *nist_info;

    // holds character sent from NIST
    char c;


    // create socket to connect to NIST
    if ((nist_socket = socket(AF_INET, SOCK_STREAM, 0)) == -1)
    {
        perror("Error creating NIST socket");
        pthread_exit(NULL);
    }


    // set up connection information
    memset(&hints, 0, sizeof(hints));

    // use IPv4
    hints.ai_family = AF_INET;

    // use TCP
    hints.ai_socktype = SOCK_STREAM;


    printf("Connecting to NIST server...\n");


    // find NIST server address
    if (getaddrinfo("time-a.nist.gov", "13", &hints, &nist_info) != 0)
    {
        fprintf(stderr, "Error getting NIST server address\n");
        close(nist_socket);
        pthread_exit(NULL);
    }


    // connect to NIST
    if (connect(nist_socket, nist_info->ai_addr, nist_info->ai_addrlen) == -1)
    {
        perror("Error connecting to NIST");
        freeaddrinfo(nist_info);
        close(nist_socket);
        pthread_exit(NULL);
    }


    printf("Connected to NIST\n");
    printf("Getting time from NIST...\n");


    // get the time from NIST
    while (read(nist_socket, &c, sizeof(char)) > 0)
    {
        // send character to our client
        write(client_socket, &c, sizeof(char));


        // star means the time message is finished
        if (c == '*')
        {
            break;
        }
    }


    printf("Time received from NIST\n");
    printf("Time sent to client\n");


    // close NIST socket
    close(nist_socket);

    // free NIST address information
    freeaddrinfo(nist_info);
    // cleanup
    if (close(client_socket) == -1) 
    {
        perror("Error closing socket");
        exit(EXIT_FAILURE);
    } 



    else
    {
        printf("Closed socket to client, exit");
    }
    
    pthread_exit(NULL);
}
