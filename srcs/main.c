#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>

#include "libk.h"
#include "libk_sv.h"
#include "libk_sb.h"

#include "server.h"

static volatile sig_atomic_t running = 1;
void handle_signal(int signal)
{
	(void)signal;
	running = 0;
}

int main(void)
{
	struct sigaction sa = {0};
	sa.sa_handler = handle_signal;
	sigemptyset(&sa.sa_mask);

	sigaction(SIGINT, &sa, NULL);
	sigaction(SIGTERM, &sa, NULL);



	t_ksb		read_buffer = {0};
	errno = 0;
	if (!k_sb_resize(&read_buffer, BUFFER_SIZE)) {
		k_printf("%s:%d: ERROR: k_sb_resize(): [%d] %s\n",
			__FILE__, __LINE__, errno, strerror(errno));
		return 1;
	}



	int			server_fd;
	int			client_fd;
	saddr_in_t	address;

	int			opt = 1;
	if ((server_fd = start_server(&address, &opt, PORT)) < 0) {
		k_sb_free(&read_buffer);
		return 1;
	}
	k_printf("Server running at http://localhost:%d\n"
		"Press CTRL+C to stop the server.\n\n", PORT);

	while (running) {
		client_fd = accept(server_fd, NULL, NULL);
		if (client_fd < 0) {
			if (errno == EINTR)
				continue;
			if (!running)
				break;
			k_printf("%s:%d: ERROR: accept() failed\n[%d] %s\n",
				__FILE__, __LINE__, errno, strerror(errno));
			continue;
		}

		if (!receive_http(client_fd, &read_buffer)) {
			http_response_500(client_fd);
			close(client_fd);
			continue;
		}
		k_printf("%s\n", read_buffer.str);

		t_http http_details = parse_http((t_ksv){.str=read_buffer.str,.len=read_buffer.len});
		if (!http_details.method) {
			k_printf("%s:%d: ERROR: Could not parse HTTP request\n", __FILE__, __LINE__);
			http_response_400(client_fd);
			close(client_fd);
			continue;
		}

		if (!route_http(client_fd, http_details))
			k_printf("%s:%d: ERROR: Failed routing\n", __FILE__, __LINE__);

		close(client_fd);
	}
	k_printf("\e[0G\e[K\nStopping server...\n");

	close(server_fd);
	k_sb_free(&read_buffer);

	k_printf("Server stopped.\n");
	return 0;
}
