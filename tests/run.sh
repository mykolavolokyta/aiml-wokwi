set -eu
gcc -std=c11 -Wall -Wextra -Werror -Ifirmware/main tests/room_test.c -o /tmp/room-test
/tmp/room-test
python tests/check.py
