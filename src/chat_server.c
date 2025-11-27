#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include "../include/ipc.h"
#include "../include/message.h"

// Client Node Structure
typedef struct client {
    ipc_handle_t handle;
    char username[USERNAME_MAX];
    pid_t pid; // For MQ routing
    struct client *next;
} client_t;

client_t *head = NULL;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

// --- Helper Functions ---

void add_client(ipc_handle_t handle, char *username, pid_t pid) {
    pthread_mutex_lock(&mutex);
    client_t *new_client = malloc(sizeof(client_t));
    new_client->handle = handle;
    new_client->pid = pid;
    strncpy(new_client->username, username, USERNAME_MAX);
    new_client->next = head;
    head = new_client;

    // For MQ: We need to open the client's queue to send back to them
    #ifdef USE_MQ
        char client_q[64];
        sprintf(client_q, "/chat_client_%d", pid);
        new_client->handle.mq_desc = mq_open(client_q, O_WRONLY);
        new_client->handle.fd = 0; // Not used in server-to-client
    #endif

    pthread_mutex_unlock(&mutex);
    printf("[INFO] User '%s' added.\n", username);
}

void remove_client(char *username) {
    pthread_mutex_lock(&mutex);
    client_t **curr = &head;
    while (*curr) {
        client_t *entry = *curr;
        if (strcmp(entry->username, username) == 0) {
            *curr = entry->next;
            ipc_close(&entry->handle);
            free(entry);
            break;
        }
        curr = &entry->next;
    }
    pthread_mutex_unlock(&mutex);
    printf("[INFO] User '%s' removed.\n", username);
}

void broadcast(message_t *msg) {
    pthread_mutex_lock(&mutex);
    client_t *curr = head;
    while (curr) {
        // Don't send back to sender if it's a broadcast
        if (strcmp(curr->username, msg->from_user) != 0) {
            ipc_send(&curr->handle, msg);
        }
        curr = curr->next;
    }
    pthread_mutex_unlock(&mutex);
}

void send_private(message_t *msg) {
    pthread_mutex_lock(&mutex);
    client_t *curr = head;
    int found = 0;
    while (curr) {
        if (strcmp(curr->username, msg->to_user) == 0) {
            ipc_send(&curr->handle, msg);
            found = 1;
            break;
        }
        curr = curr->next;
    }
    pthread_mutex_unlock(&mutex);

    // Notify sender if user not found (Logic omitted for brevity, but easy to add)
}

void send_user_list(ipc_handle_t *requester_handle) {
    message_t msg;
    msg.type = MSG_LIST_RESP;
    strcpy(msg.from_user, "SERVER");
    strcpy(msg.text, "Online: ");

    pthread_mutex_lock(&mutex);
    client_t *curr = head;
    while (curr) {
        strcat(msg.text, curr->username);
        strcat(msg.text, ", ");
        curr = curr->next;
    }
    pthread_mutex_unlock(&mutex);

    ipc_send(requester_handle, &msg);
}

// --- Thread Handler ---

void *client_thread(void *arg) {
    client_t *temp = (client_t*)arg;
    ipc_handle_t client_handle = temp->handle;
    free(temp); // Free the temp holder, not the node

    message_t msg;
    char my_username[USERNAME_MAX] = {0};

    while (ipc_recv(&client_handle, &msg) > 0) {
        if (msg.type == MSG_JOIN) {
            strncpy(my_username, msg.from_user, USERNAME_MAX);
            add_client(client_handle, my_username, msg.client_pid);

            // Announce
            message_t announce;
            announce.type = MSG_SERVER_INFO;
            sprintf(announce.text, "%s joined the chat.", my_username);
            strcpy(announce.from_user, "SERVER");
            broadcast(&announce);
        }
        else if (msg.type == MSG_BROADCAST) {
            printf("[MSG] %s: %s\n", msg.from_user, msg.text);
            broadcast(&msg);
        }
        else if (msg.type == MSG_PRIVATE) {
            printf("[PRIV] %s -> %s\n", msg.from_user, msg.to_user);
            send_private(&msg);
        }
        else if (msg.type == MSG_LIST_REQ) {
            // Need to find the specific handle in the list to reply to
            pthread_mutex_lock(&mutex);
            client_t *curr = head;
            while(curr) {
                if(strcmp(curr->username, msg.from_user) == 0) {
                    send_user_list(&curr->handle);
                    break;
                }
                curr = curr->next;
            }
            pthread_mutex_unlock(&mutex);
        }
        else if (msg.type == MSG_LEAVE) {
            break;
        }
    }

    if (strlen(my_username) > 0) {
        remove_client(my_username);
        message_t leave;
        leave.type = MSG_SERVER_INFO;
        sprintf(leave.text, "%s left the chat.", my_username);
        strcpy(leave.from_user, "SERVER");
        broadcast(&leave);
    }
    return NULL;
}

// --- MQ Specific Server Loop (Single Threaded Logic for MQ simplicity) ---
// Note: Implementing true threading for MQ is complex.
// For MQ mode, we iterate the receive loop and dispatch.
void run_mq_server(ipc_handle_t server_handle) {
    message_t msg;
    while (1) {
        if (ipc_recv(&server_handle, &msg) >= 0) {
            // In MQ mode, every message is an "event"
            // We need to look up the client based on PID or Username each time
            // or Maintain a session list.

            if (msg.type == MSG_JOIN) {
                // Create a dummy handle for the list
                ipc_handle_t c_handle = {0};
                add_client(c_handle, msg.from_user, msg.client_pid);
                 // Announce
                message_t announce = { .type = MSG_SERVER_INFO };
                sprintf(announce.text, "%s joined.", msg.from_user);
                broadcast(&announce);
            }
            else if (msg.type == MSG_BROADCAST) broadcast(&msg);
            else if (msg.type == MSG_PRIVATE) send_private(&msg);
            else if (msg.type == MSG_LIST_REQ) {
                 // Find requester
                 pthread_mutex_lock(&mutex);
                 client_t *curr = head;
                 while(curr) {
                     if(curr->pid == msg.client_pid) {
                         send_user_list(&curr->handle);
                         break;
                     }
                     curr = curr->next;
                 }
                 pthread_mutex_unlock(&mutex);
            }
        }
    }
}

int main() {
    ipc_handle_t server_handle;
    ipc_server_init(&server_handle);
    printf("Server Started.\n");

    #ifdef USE_MQ
        run_mq_server(server_handle);
    #else
        // Socket Loop
        while (1) {
            ipc_handle_t client_handle;
            if (ipc_accept(&server_handle, &client_handle)) {
                client_t *t = malloc(sizeof(client_t));
                t->handle = client_handle;
                pthread_t tid;
                pthread_create(&tid, NULL, client_thread, t);
            }
        }
    #endif

    ipc_cleanup_server(&server_handle);
    return 0;
}