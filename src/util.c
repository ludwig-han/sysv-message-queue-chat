#include "util.h"
#include <unistd.h>
#include <string.h>
#include <signal.h>

int server_qid = -1;
int client_qid_in = -1;

void cleanup_handler(int signum) {
	printf("\nsignal %d detected. queue will be terminated\n", signum);

	// in case of Server
	if (server_qid != -1) {
		if (msgctl(server_qid, IPC_RMID, NULL) == -1) {
			perror("msgctl server_qid IPC_RMID");
		}

		printf("Server queue %d has been terminated.\n", server_qid);
	}

	if (client_qid_in != -1) {
		if (msgctl(client_qid_in, IPC_RMID, NULL) == -1) {
			perror("msgctl cleint_qid_in IPC_RMID");
		}

		printf("Client queue %d has been terminated.\n", client_qid_in);
	}

	_exit(0);

}
int send_message(int qid, void *msg) {
	if (msgsnd(qid, msg, sizeof(Msg) - sizeof(long), 0) == -1) {
		perror("msgsnd failed");
		return -1;
	}
	return 0;
}

int receive_message(int qid, void *msg) {
	if (msgrcv(qid, msg, sizeof(Msg) - sizeof(long), 0, 0) == -1) {
		perror("msgrv failed");
		return -1;
	}
	return 0;
}

void perror_exit(const char *msg) {
	perror(msg);
	exit(EXIT_FAILURE);
}

int find_client(ClientInfo* clients, pid_t pid) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].pid == pid) return i;
    }
    return -1;
}

int unicast(ClientInfo* clients, int current_user_count, const char* text, pid_t sender_pid) {
	for (int i = 0; i < current_user_count; i++) {
		Msg msg_;
		//msg_.pid = clients[i].pid;
		strcpy(msg_.text, text);
		msg_.mtype = MSG_TYPE_CHAT;
		msg_.pid = sender_pid;
		if (send_message(clients[i].qid, &msg_) == -1) {
			perror("unicast");
			return -1;
		}
	}
	return 0;
} 
