#include <errno.h>
#include <string.h>
#include <stdlib.h>

#include "libk.h"
#include "server.h"

bool	method_get(int client_fd, t_http http)
{
	char	filepath[1024];

	if (false) {
	}
	else {
		k_snprintf(filepath, sizeof(filepath) - sizeof("/index.html"), "public%s", http.path);
		if (!send_file_to_client(client_fd, filepath)) {
			k_fprintf(2, "%s:%d: ERROR: Could not send file: %s\n",
				__FILE__, __LINE__, filepath);
			return false;
		}
	}
	return true;
}

bool	route_http(int client_fd, t_http http)
{
	if (!k_strcmp(http.method, "GET"))
		return method_get(client_fd, http);
	k_fprintf(2, "%s:%d: \e[1;31mERROR: Unhandled HTTP request.\e[0m %s %s %s\n%s\n",
		__FILE__, __LINE__, http.method, http.path, http.version, http.content);
	http_response_500(client_fd);
	return false;
}
