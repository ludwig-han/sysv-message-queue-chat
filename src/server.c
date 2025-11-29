#include <stdio.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <string.h>
#include <sys/msg.h>
#include "ipc.h"
#include "util.h"

int main()
{
    ClientInfo clients[MAX_CLIENTS];
    int user_index = 0;         // number of users - 1

    // To send msg to clients
    msg msg_out; 

	// To receive msg from clients
	key_t key_in;
	msg msg_in;


	// To send msg to each clients
	key_t key_out1, key_out2, key_out3;


	// <=========== Create msg queue to receive msgs from client ============>
	key_in = ftok(MSG_KEY_PATH, MSG_KEY_ID);
	if (key_in == -1) {
		perror("ftok failed");
		exit(1);
	}

	int id_in = msgget(key_in, IPC_CREAT | 0644);
	if (id_in == -1) {
		perror("msgget failed");
		exit(1);
	}

	// <============ Start listening to client =============>
	while (1) {

		receive_message(id_in, &msg_in);
		
		switch (msg_in.mtype) {
			case MSG_TYPE_JOIN:
//				printf("Received msg\tmtype: %ld\tpid: %d\n", msg_in.mtype, msg_in.pid);
                if (user_index >= MAX_CLIENTS) {
                    printf("Error: Too many users!\n");
                    msg_out.mtype = MSG_TYPE_ERROR;
                    strcpy(msg_out.text, "Error: Too many users!");
                    send_message(id_in, &msg_out);
                } else {
                    int client = find_client(clients, msg_in.pid);
                    if (client != -1) {     // pid already exists

                    } else {
                        clients[user_index].pid = msg_in.pid;
                        clients[user_index].key = ftok(MSG_KEY_PATH, msg_in.pid);
                        if (clients[user_index].key != -1) {        // key generate success
                            
                       } else {             // key generate fail
                            perror("ftok error in JOIN");
                            msg_out.mtype = MSG_TYPE_ERROR;
                            strcpy(msg_out.text, "Error: ftok error in JOIN");
                            send_message(id_in, &msg_out);
 
                        }
                    }

                }

				break;

			case MSG_TYPE_CHAT:
				break;

			default:
				printf("Error: Unknown Message Type\n");
		}
	}

	return 0;
}
