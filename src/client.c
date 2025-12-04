#include <stdio.h>
#include <sys/msg.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "ipc.h"
#include "util.h"

extern int client_qid_in;

int main()
{
	signal(SIGINT, cleanup_handler);
	signal(SIGTERM, cleanup_handler);

	char input_buf[MSG_SIZE];

	// for sending message to Server (SERVER MAIN QUEUE)
	int qid_out;
	key_t key_out;
	Msg send_msg;

	// for receiving message from Server (DEDICATED CLIENT QUEUE)
	int qid_in;
//	key_t key_in;		// IPC_PRIVATE will be used
	Msg recv_msg;

//	int parent_pid = getpid();
	int child_pid;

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
	} else {
		send_msg.qid = qid_in;				// msgs from server will come in qid_in
		client_qid_in = qid_in;
	}
    send_message(qid_out, &send_msg);


	// <========= Receive response from server ========> 
	receive_message(qid_in, &recv_msg);
    if (recv_msg.mtype == MSG_TYPE_ERROR) {
        printf("%s\n", recv_msg.text);      // error: too many users
        exit(1);
    }

    if (recv_msg.mtype != MSG_TYPE_SUCCESS) {   // error: unexpected mtype (expected SUCCESS)
        printf("Error: Unexpected mtype(mtype: %ld)\n", recv_msg.mtype);
        exit(1);
    } else {
		printf("%s\n", recv_msg.text);
	}

    // start fork()
	if ((child_pid = fork()) == 0) {			// child process: receive message from server
		pid_t my_pid = getpid();

		while (1) {
			if (getpid() == 1 || getppid() == -1) {
				printf("[Child Process] Parent died. Exiting.\n");
				break;
			}

			receive_message(qid_in, &recv_msg);
			if (recv_msg.pid != getppid() ) {
				printf("%s", recv_msg.text);
				fflush(stdout);
			}
		};
	} else {
		fclose(stdout);			// parent will not print: only input and send

		while(1) {
			fflush(stdout);
			fgets(input_buf, MSG_SIZE, stdin);
			
			// if user wants to quit
			if (strcmp(input_buf, "/q\n") == 0 || strcmp(input_buf, "/Q\n") == 0) {
				// send LEAVE message to serer
				send_msg.mtype = MSG_TYPE_LEAVE;
				send_message(qid_out, &send_msg);

				break;			
			} else {
				send_msg.mtype = MSG_TYPE_CHAT;
				strcpy(send_msg.text, input_buf);

				send_message(qid_out, &send_msg);
			}
		}

		
		// <=========== exit logic ===============>
		if (child_pid > 0) {
			kill(child_pid, SIGTERM);
			waitpid(child_pid, NULL, 0);
		}

		if (msgctl(qid_in, IPC_RMID, NULL) == -1) {
			perror("msgctl qid_in IPC_RMID");
		}

		printf("Client has been terminated\n");
		exit(0);
	}

	return 0;
}
