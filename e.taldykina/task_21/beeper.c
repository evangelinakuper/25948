#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <string.h>
#include <termios.h>

volatile sig_atomic_t beep_count = 0;
struct termios orig_termios;

// обработчик SIGINT - издает звуковой сигнал и увеличивает счетчик
void sigint_handler(int sig) {
    write(STDOUT_FILENO, "\a", 1);
    beep_count++;
}

// обработчик SIGQUIT - выводит количество сигналов и завершает программу
void sigquit_handler(int sig) {
    char buffer[100];
    int len = snprintf(buffer, sizeof(buffer),
        "Всего прозвучало сигналов: %d\nПрограмма завершена по SIGQUIT\n",
        beep_count);
    write(STDOUT_FILENO, buffer, len);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
    _exit(EXIT_SUCCESS);
}

int main() {
    // сохраняем настройки терминала и отключаем ECHOCTL чтобы ^C не печаталось
    tcgetattr(STDIN_FILENO, &orig_termios);
    struct termios raw = orig_termios;
    raw.c_lflag &= ~ECHOCTL;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);

    // настраиваем обработчик SIGINT через sigaction с флагом SA_RESTART
    struct sigaction sa_int;
    sa_int.sa_handler = sigint_handler;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = SA_RESTART;
    sigaction(SIGINT, &sa_int, NULL);

    // настраиваем обработчик SIGQUIT
    struct sigaction sa_quit;
    sa_quit.sa_handler = sigquit_handler;
    sigemptyset(&sa_quit.sa_mask);
    sa_quit.sa_flags = 0;
    sigaction(SIGQUIT, &sa_quit, NULL);

    printf("Пищалка запущена!\n");
    printf("Нажмите Ctrl+C - будет звуковой сигнал\n");
    printf("Нажмите Ctrl+\\ - программа завершится с подсчетом сигналов\n");
    printf("Ожидаю сигналов...\n");

    // бесконечный цикл с pause - ждем сигналов
    while (1) {
        pause();
    }

    return 0;
}
