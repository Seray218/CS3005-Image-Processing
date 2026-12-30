#include "session.h"

int main(void)
{
    Session session;
    session_init(&session);
    session_run_menu(&session);
    session_free(&session);
    return 0;
}
