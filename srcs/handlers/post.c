#include <stdio.h>
#include <stdlib.h>

#include "libk.h"
#include "json/json.h"
#include "server.h"

bool http_post_post(int client_fd, t_http http)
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

	long	number = 0;
	const char	*string = NULL;
	for (struct json_object_element_s *e = obj->start; e; e = e->next) {
		if (!k_strcmp((char *)e->name->string, "string")) {
			struct json_string_s *s = json_value_as_string(e->value);
			if (s)
				string = s->string;
			else
				printf("No string\n");
		}
		else if (!k_strcmp((char *)e->name->string, "number")) {
			struct json_number_s *n = json_value_as_number(e->value);
			if (n)
				number = k_atol((char *)n->number);
			else
				printf("No number\n");
		}
	}

	k_printf("Number => %#x\nString => %s\n", number, string);
	free(root);
	http_response(client_fd, 200, "OK", "application/json",
		"{"
			"\"success\":true,"
			"\"message\":\"Good job!\""
		"}"
	);
	return true;
}
