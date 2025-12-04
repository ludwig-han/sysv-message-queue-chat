#ifndef UTIL_H
#define UTIL_H

#include <stdio.h>
#include <stdlib.h>
#include <sys/msg.h>
#include "ipc.h"

#define MAX_CLIENTS 10

void cleanup_handler(int signum);

int send_message(int qid, void *msg);

int receive_message(int qid, void *msg);

void perror_exit(const char *msg);

int find_client(ClientInfo* clients, pid_t pid);

int unicast(ClientInfo* clients, int user_index, const char* msg, pid_t sender_pid);
#endif
