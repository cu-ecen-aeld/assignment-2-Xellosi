#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <writefile> <writestr>\n", argv[0]);
        return 1;
    }

	openlog("writer", LOG_PID, LOG_USER);

	const char *writefile = argv[1];
	size_t total = 0;
	for (int i = 2; i < argc; i++) {
		total += strlen(argv[i]);
		if (i > 2) {
			total += 1;
		}
	}

	char *writestr = malloc(total + 1);
	if (writestr == NULL) {
		syslog(LOG_ERR, "Failed to allocate write buffer");
		fprintf(stderr, "Error: Could not allocate write buffer\n");
		closelog();
		return 1;
	}

	size_t offset = 0;
	for (int i = 2; i < argc; i++) {
		if (i > 2) {
			writestr[offset++] = ' ';
		}
		size_t len = strlen(argv[i]);
		memcpy(writestr + offset, argv[i], len);
		offset += len;
	}
	writestr[offset] = '\0';

	syslog(LOG_DEBUG, "Writing %s to %s", writestr, writefile);

	int fd = open(writefile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd == -1) {
		syslog(LOG_ERR, "Failed to open %s: %s", writefile, strerror(errno));
		fprintf(stderr, "Error: Could not open %s: %s\n", writefile, strerror(errno));
		free(writestr);
		closelog();
		return 1;
	}

	size_t write_len = strlen(writestr);
	size_t write_offset = 0;
	while (write_offset < write_len) {
		ssize_t written = write(fd, writestr + write_offset, write_len - write_offset);
		if (written < 0) {
			if (errno == EINTR) {
				continue;
			}
			syslog(LOG_ERR, "Failed to write to %s: %s", writefile, strerror(errno));
			fprintf(stderr, "Error: Could not write to %s: %s\n", writefile, strerror(errno));
			free(writestr);
			close(fd);
			closelog();
			return 1;
		}
		if (written == 0) {
			syslog(LOG_ERR, "Failed to write to %s: short write", writefile);
			fprintf(stderr, "Error: Could not write to %s: short write\n", writefile);
			free(writestr);
			close(fd);
			closelog();
			return 1;
		}
		write_offset += (size_t)written;
	}

	if (close(fd) != 0) {
		syslog(LOG_ERR, "Failed to close %s: %s", writefile, strerror(errno));
		fprintf(stderr, "Error: Could not close %s: %s\n", writefile, strerror(errno));
		free(writestr);
		closelog();
		return 1;
	}

	free(writestr);
	closelog();
	return 0;
}
