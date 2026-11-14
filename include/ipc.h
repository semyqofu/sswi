#ifndef SSWI_IPC_H
#define SSWI_IPC_H

#include "common.h"

// Returns true if server was started, false if already running or error
bool ipc_server_init(void);
void ipc_server_shutdown(void);

// Client-side: sends command string to daemon, prints response
bool ipc_send_command(const char *cmd, char *response_buf, size_t response_len);

#endif // SSWI_IPC_H
