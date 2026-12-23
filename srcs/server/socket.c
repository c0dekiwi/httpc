#include <errno.h>
#include <string.h>
#include <netinet/in.h>
#include <unistd.h>

#include "libk.h"

#include "server.h"

// Returns the server fd
// -1 on error
int start_server(saddr_in_t *address, int *opt, int port)
{
	int server_fd;

	errno = 0;
	if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
		k_fprintf(2, "%s:%d: ERROR: Could not open server fd.\n[%d] %s\n",
			__FILE__, __LINE__, errno, strerror(errno));
		return -1;
	}
	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, opt, sizeof(*opt)) < 0) {
		k_fprintf(2, "%s:%d: ERROR: Could not set socket options.\n[%d] %s\n",
			__FILE__, __LINE__, errno, strerror(errno));
		close(server_fd);
		return -1;
	}
	address->sin_family = AF_INET;
	address->sin_addr.s_addr = INADDR_ANY;
	address->sin_port = htons(port);

	if (bind(server_fd, (struct sockaddr *)address, sizeof(*address)) < 0) {
		k_fprintf(2, "%s:%d: ERROR: Could not bind server fd to socket.\n[%d] %s\n",
			__FILE__, __LINE__, errno, strerror(errno));
		close(server_fd);
		return -1;
	}
	if (listen(server_fd, 10) < 0) {
		k_fprintf(2, "%s:%d: ERROR: Could not start listening on port %d.\n[%d] %s\n",
			__FILE__, __LINE__, port, errno, strerror(errno));
		close(server_fd);
		return -1;
	}

	return server_fd;
}
