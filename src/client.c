#include <stdio.h>
#include <sys/msg.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include "ipc.h"
#include "util.h"


int main()
{
	char input_buf[MSG_SIZE];

	// for sending message to Server (SERVER MAIN QUEUE)
	int qid_out;
	key_t key_out;
	Msg send_msg;

	// for receiving message from Server (DEDICATED CLIENT QUEUE)
	int qid_in;
//	key_t key_in;		// IPC_PRIVATE will be used
	Msg recv_msg;
	

	// <======== Generate 2 queues and send JOIN message to server========>
	key_out = ftok(MSG_KEY_PATH, MSG_KEY_ID);
	if (key_out == -1) {
		perror("ftok failed");
		exit(1);
	}

	qid_out = msgget(key_out, 0);						// generate qid to send msg to server
	if (qid_out == -1) {
		perror("msgget failed");
		exit(1);
	}

    send_msg.mtype = MSG_TYPE_JOIN;
    send_msg.pid = getpid();
	qid_in = msgget(IPC_PRIVATE, 0666 | IPC_CREAT);		// generate qid to receive msg from server
	if (qid_in == -1) {
		perror("msgget qid_in");
		exit(1);
	} else
		send_msg.qid = qid_in;				// msgs from server will come in qid_in
    send_message(qid_out, &send_msg);


	// <========= Receive response from server ========> 
	receive_message(qid_in, &recv_msg);
    if (recv_msg.mtype == MSG_TYPE_ERROR) {
        printf("%s\n", recv_msg.text);      // error: too many users
        exit(1);
    }

    if (recv_msg.mtype != MSG_TYPE_SUCCESS) {   // error: unexpected mtype (expected SUCCESS)
        printf("Error: Unexpected mtype(mtype: %d)\n", recv_msg.mtype);
        exit(1);
    } else {
		printf("%s\n", recv_msg.text);
	}

    // start fork()
	if (fork() == 0) {			// child process: receive message from server
		while (1) {
			receive_message(qid_in, &recv_msg);
			printf("%s\n", recv_msg.text);
			fflush(stdout);
		};
	} else {
		while(1) {
			fflush(stdout);
			fgets(input_buf, MSG_SIZE, stdin);
			send_msg.mtype = MSG_TYPE_CHAT;
			strcpy(send_msg.text, input_buf);

			send_message(qid_out, &send_msg);
		}
	}

	return 0;
}
