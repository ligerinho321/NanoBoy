#include <gui/nanoboy/nanoboy.hpp>

int main(int n_args, char** args){
    emu_unused(n_args);
    emu_unused(args);

    nanoboy_t* nanoboy = new nanoboy_t();
    
    nanoboy->run();
    
    delete nanoboy;
    
    return 0;
}