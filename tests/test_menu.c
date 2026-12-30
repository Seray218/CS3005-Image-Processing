#include "session.h"
#include <assert.h>
#include <string.h>

int main(void)
{
    const char *input = "test_menu_input.tmp";
    FILE *f = fopen(input, "wb");
    assert(f);
    assert(fputs("load data/small.pgm\r\nbright\rness 2\n", f) >= 0);
    assert(fwrite("neg\0ative\n", 1, 10, f) == 10);
    assert(fputs("negative", f) >= 0);
    for (int i = 0; i < 1050; ++i)
        assert(fputc(' ', f) != EOF);
    assert(fputs("\nexit\ndiscard\n", f) >= 0);
    assert(fclose(f) == 0);
    assert(freopen(input, "r", stdin));
    Session s = {0};
    session_run_menu(&s);
    assert(s.current && s.current->width == 4 && s.current->height == 2);
    assert(!memcmp(s.current->pixels, (uint8_t[]){0,1,2,3,4,5,6,7}, 8));
    assert(!session_dirty(&s) && !session_undo(&s));
    session_free(&s);
    fclose(stdin);
    assert(remove(input) == 0);
    puts("Menu input regression passed.");
}
