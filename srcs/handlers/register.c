#include <stdio.h>
#include <stdlib.h>

#include "libk.h"
#include "json/json.h"
#include "server.h"

bool http_post_register(int client_fd, t_http http)
{
	t_ksv	body = k_strtosv(http.content);

	struct json_value_s *root = json_parse(body.str, body.len);
	if (!root)
		return false;

	struct json_object_s *obj = json_value_as_object(root);
	if (!obj) {
		free(root);
		return false;
	}

	k_printf("INFO: %s\n", http.content);
	for (struct json_object_element_s *e = obj->start; e; e = e->next) {
		if (!k_strcmp((char *)e->name->string, "name")) {
			struct json_string_s *s = json_value_as_string(e->value);
			if (s) {
				printf("Name: %.*s\n", (int)s->string_size, s->string);
			}
			else
				printf("No name\n");
		}
		else if (!k_strcmp((char *)e->name->string, "email")) {
			struct json_string_s *s = json_value_as_string(e->value);
			if (s) {
				printf("Email: %.*s\n", (int)s->string_size, s->string);
			}
			else
				printf("No email\n");
		}
		else if (!k_strcmp((char *)e->name->string, "password")) {
			struct json_string_s *s = json_value_as_string(e->value);
			if (s) {
				printf("Password: %.*s\n", (int)s->string_size, s->string);
			}
			else
				printf("No password\n");
		}
	}

	http_response(client_fd, 201, "Created", "application/json",
		"{"
			"\"success\":true,"
			"\"message\":\"Account created successfully.\""
		"}"
	);

	free(root);
	return true;
}
