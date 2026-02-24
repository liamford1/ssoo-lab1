#include <fcntl.h> /* To use open, read, write, close */
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

const char *log_file = "mycalc.log";

//helper to write a string to a file descriptor
ssize_t write_str(int fd, const char *str) {
    return write(fd, str, strlen(str));
}

/* converts number to string so we can print it we extract digits with mod 10 in backwards order then reverse */
void int_to_str(long n, char *buf) {
  int i = 0;
  int neg = 0;

  //handle zero
  if (n == 0) {
    buf[0] = '0';
    buf[1] = '\0';
    return;
  }

  //handle negatives
  if (n < 0) {
    neg = 1;
    n = -n;
  }

  //get digits in reverse
  while (n > 0) {
    buf[i] = (char)('0' + (n % 10));
    n = n / 10;
    i++;
  }

  if (neg) {
    buf[i] = '-';
    i++;
  }
  buf[i] = '\0';

  //reverse string back to correct order
  int start = 0;
  int end = i - 1;
  while (start < end) {
      char temp = buf[start];
      buf[start] = buf[end];
      buf[end] = temp;
      start++;
      end--;
  }
}

//custom atoi to avoid using stdlib
long str_to_int(const char *str) {
    long result = 0;
    int i = 0;
    int neg = 0;

    if (str[0] == '-') {
        neg = 1;
        i = 1;
    }

    while (str[i] >= '0' && str[i] <= '9') {
        result = result * 10 + (str[i] - '0');
        i++;
    }

    if (neg) result = -result;
    return result;
}

int main(int argc, char *argv[]) {

  /* Complete */
  if (argc == 3 && strcmp(argv[1], "-b") == 0) {
    //history mode to read a specific line from log

    long line_num = str_to_int(argv[2]);
    if (line_num <= 0) {
      write_str(2, "Error: Invalid line number\n");
      return -1;
    }

    int fd = open(log_file, O_RDONLY);
    if (fd < 0) {
      write_str(2, "Error: Cannot open log file\n");
      return -1;
    }

    //read file byte by byte and count newlines to find correct line
    char c;
    long current_line = 1;
    char line_buf[256];
    int line_len = 0;
    int found = 0;

    while (read(fd, &c, 1) == 1) {
      if (current_line == line_num) {
        //correct line found, storing chars
        if (c == '\n') {
          found = 1;
          break;
        }
        line_buf[line_len] = c;
        line_len++;
      } else if (c == '\n') {
        current_line++;
      }
    }
    close(fd);

    //line not found
    if (!found || line_len == 0) {
      write_str(2, "Error: Invalid line number\n");
      return -1;
    }

    //print the line we found
    char buf[32];
    write_str(1, "Line ");
    int_to_str(line_num, buf);
    write_str(1, buf);
    write_str(1, ": ");
    line_buf[line_len] = '\0';
    write_str(1, line_buf);
    write_str(1, "\n");

  } else if (argc == 4) {
    //calc mode, parses args to get the 2 numbers and the operator

    long num1 = str_to_int(argv[1]);
    long num2 = str_to_int(argv[3]);
    char op = argv[2][0];

    //check valid operator
    if (op != '+' && op != '-' && op != 'x' && op != '/') {
      write_str(2, "Error: invalid operator\n");
      return -1;
    }

    //do calculation
    long result = 0;
    if (op == '+') {
      result = num1 + num2;
    } else if (op == '-') {
      result = num1 - num2;
    } else if (op == 'x') {
      result = num1 * num2;
    } else if (op == '/') {
      if (num2 == 0) {
        write_str(2, "Error: Division by zero\n");
        return -1;
      }
      result = num1 / num2;
    }

    //print result to stdout
    char buf[32];
    write_str(1, "Operation: ");
    int_to_str(num1, buf);
    write_str(1, buf);
    write_str(1, " ");
    buf[0] = op;
    buf[1] = '\0';
    write_str(1, buf);
    write_str(1, " ");
    int_to_str(num2, buf);
    write_str(1, buf);
    write_str(1, " = ");
    int_to_str(result, buf);
    write_str(1, buf);
    write_str(1, "\n");

    //write result to log file
    int fd = open(log_file, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) {
      write_str(2, "Error: Cannot open log file\n");
      return -1;
    }
    write_str(fd, "Operation: ");
    int_to_str(num1, buf);
    write_str(fd, buf);
    write_str(fd, " ");
    buf[0] = op;
    buf[1] = '\0';
    write_str(fd, buf);
    write_str(fd, " ");
    int_to_str(num2, buf);
    write_str(fd, buf);
    write_str(fd, " = ");
    int_to_str(result, buf);
    write_str(fd, buf);
    write_str(fd, "\n");
    close(fd);

  } else {
    //failure because of wrong number of args

    write_str(2, "Usage (1): ./mycalc <num1> <operation (+|-|x|/)> <num2>\n");
    write_str(2, "Usage (2): ./mycalc -b <num operation>\n");
    return -1;
  }

  return 0;
}
