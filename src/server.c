#include <stdio.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <signal.h>
#include <string.h>
#include <sys/msg.h>
#include "ipc.h"
#include "util.h"

extern int server_qid;

int main()
{
	signal(SIGINT, cleanup_handler);
	signal(SIGTERM, cleanup_handler);

    ClientInfo clients[MAX_CLIENTS];
	char text_[MSG_SIZE];
    int current_user_count = 0;         // number of users

    // To send msg to clients
    Msg msg_out; 

	// To receive msg from clients
	key_t key_in;
	Msg msg_in;


	printf("[BOOT] Server Starting...\n");

	// <=========== Create msg queue to receive msgs from client ============>
	key_in = ftok(MSG_KEY_PATH, MSG_KEY_ID);
	if (key_in == -1) {
		perror("ftok failed");
		exit(1);
	}
	printf("[BOOT] Key Generated.\n");

	int queue_in = msgget(key_in, IPC_CREAT | 0644);
	if (queue_in == -1) {
		perror("msgget failed");
		exit(1);
	}
	server_qid = queue_in;
	printf("[BOOT] Queue Generated.\n");
	printf("[SERVER] Server has been openned successfully! Waiting users...\n");

	// <============ Start listening to client =============>
	while (1) {

		receive_message(queue_in, &msg_in);
		
		switch (msg_in.mtype) {
			case MSG_TYPE_JOIN:
                // Check if queue is full
                if (current_user_count >= MAX_CLIENTS) {
                    printf("Error: Too many users!\n");
                    msg_out.mtype = MSG_TYPE_ERROR;
					msg_out.pid = getpid();
                    strcpy(msg_out.text, "Error: Too many users!");
                    send_message(msg_in.qid, &msg_out);
                    break;
                }

                // Check if client already exists
                int client = find_client(clients, msg_in.pid);
                if (client != -1) {  
                    printf("Error: pid already exists\n");
                    msg_out.mtype = MSG_TYPE_ERROR;
					msg_out.pid = getpid();
                    strcpy(msg_out.text, "Error: pid already exists");
                    send_message(msg_in.qid, &msg_out);
                    break;
                }

                // Check if key generated successfully
                clients[current_user_count].pid = msg_in.pid;
                clients[current_user_count].key = ftok(MSG_KEY_PATH, msg_in.pid);
                if (clients[current_user_count].key == -1) {                         
                    perror("ftok error in JOIN");
                    msg_out.mtype = MSG_TYPE_ERROR;
					msg_out.pid = getpid();
                    strcpy(msg_out.text, "Error: ftok error in JOIN");
                    send_message(msg_in.qid, &msg_out);
                    break;
                }

				// JOIN success process
				msg_out.mtype = MSG_TYPE_SUCCESS;
				msg_out.pid = getpid();
				clients[current_user_count].qid = msg_in.qid;
				strcpy(msg_out.text, "Server joined successfully!");
				send_message(clients[current_user_count].qid, &msg_out);
				printf("[LOG] New client [%d] has joined the server.\n", clients[current_user_count].pid);
				
				// Unicast about new user
				sprintf(text_, "[System] %d has joined!\n", clients[current_user_count].pid);
				current_user_count++;
				unicast(clients, current_user_count, text_, getpid());


				break;

			case MSG_TYPE_CHAT:
				snprintf(text_, MSG_SIZE, "user%d: %s", (int)msg_in.pid, msg_in.text);
				unicast(clients, current_user_count, text_, msg_in.pid);
				printf("%s", text_);
				break;

			case MSG_TYPE_LEAVE:
				// find the client who wants to leave
				int leaving_client_index = find_client(clients, msg_in.pid);
				if (leaving_client_index == -1) {
					printf("[ERROR] Unable to complete LEAVE request from user%d\n", msg_in.pid);
					break;
				}

				// replace leaving client to last client (last client index will be reset)
				if (leaving_client_index != current_user_count - 1) {
					clients[leaving_client_index] = clients[current_user_count -1];
				}

				// send other clients
				snprintf(text_, MSG_SIZE, "[SERVER] user%d has left the chatting.\n", (int)msg_in.qid);
				unicast(clients, current_user_count, text_, msg_in.pid);
				printf("%s", text_);
				
				// decreate current user count
				current_user_count--;
				break;

			default:
				printf("Error: Unknown Message Type\n");
		}
	}

	return 0;
}
