#ifndef IPC_H
#define IPC_H

#define MSG_KEY_PATH "."
#define MSG_KEY_ID 1

#define MSG_SIZE 256

#define MSG_TYPE_JOIN 1
#define MSG_TYPE_CHAT 2
#define MSG_TYPE_LEAVE 3
#define MSG_TYPE_ERROR 4
#define MSG_TYPE_SUCCESS 5

typedef struct {
	long mtype;				// JOIN, CHAT, LEAVE, ERROR
	char text[MSG_SIZE];	// text message to send
	pid_t pid;				// needed if mtype == MSG_TYPE_JOIN
	int qid;				// needed if mtype == MSG_TYPE_JOIN
} Msg;

typedef struct {
    pid_t pid;              // client's pid to make key(ftok) or identify
    key_t key;              // just in case
    int qid;	           // msgid for msgsnd() to send msg
    int isConnected;        // set if connected
} ClientInfo;

#endif
