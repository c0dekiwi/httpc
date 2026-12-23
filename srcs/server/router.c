#include <errno.h>
#include <string.h>
#include <stdlib.h>

#include "libk.h"
#include "server.h"

bool route_get_generic(int client_fd, t_http http)
{
	char *filepath = k_calloc(k_strlen(http.path) + 10, sizeof(*filepath));

	if (!filepath)
		k_fprintf(2, "%s:%d: ERROR: Memory\n[%d] %s\n",
			__FILE__, __LINE__, errno, strerror(errno));
	else {
		k_snprintf(filepath, k_strlen(http.path) + 10, "public/%s", http.path);
		if (!send_file_to_client(client_fd, filepath)) {
			k_fprintf(2, "%s:%d: ERROR: Could not send file: %s\n",
				__FILE__, __LINE__, filepath);
		}
		free(filepath);
	}
	return true;
}

bool route_http(int client_fd, t_http http)
{
	if (!k_strcmp(http.method, "GET")) {
		if (!k_strcmp(http.path, "/")) {
			if (!send_file_to_client(client_fd, "public/index.html")) {
				k_fprintf(2, "%s:%d: ERROR: Could not send file: %s\n",
					__FILE__, __LINE__, "public/index.html");
				return false;
			}
			return true;
		}
		else
			return route_get_generic(client_fd, http);
	}
	k_fprintf(2, "%s:%d: \e[1;31mERROR: Unhandled HTTP request.\e[0m %s %s %s\n%s\n",
		__FILE__, __LINE__, http.method, http.path, http.version, http.content);
	http_response_500(client_fd);
	return false;
}
