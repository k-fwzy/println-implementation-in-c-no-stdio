# print_f/println_f implementation in c (without stdio)

usage:
```c
    println("hello world"); // standard line print

    print_f("hello {}\n", "world");
    println_f("9 + 10 = {}", 21); // formatted line print

    int* block = malloc(sizeof(int));
    *block = 21;
    println_f("address of block {}, value: {}", block, *block);
    // output: address of block <addr>, value: 21

    free(block);
    block = nullptr;
    println_f("the pointer is now {}", block);
    // output: the pointer is now ((null))

    println_f("pretty printed hex value: {:#x} {:#X}", 16, 10);
    // output: pretty printed hex value: 0x10, 0XA

    println_f("{:.3} {} whoops little clumsy :o", 3.141592); // messed up my values
    // output: 3.142 ((missing)) whoops little clumsy :o 

    println_f("{{ message: {} }}", "i am the best programmer on earth");
    // output: { message: i am the best programmer on earth }

    println_f("{ uh oh"); // messed up my formatting
    // output: ((bad spec))
    println_f("{:p}, {:p}", "hello world", (void*)"hello again");
    // output ((bad type)) <addr>

    // formatted error message example 
    eprintln_f("upload failed for {}: sent {:#x} bytes at {:.1} mb/s",
               "backup.zip", 4096, 2.52);
    // output: upload failed for backup.zip: sent 0x1000 bytes at 2.5 mb/s
```

run:
```bash
    # if your compiler supports c23
    gcc main.c && ./a.out
    clang main.c && ./a.out

    # otherwise add '-std=c23' or '-std=c2x'
    gcc main.c -std=c23 && ./a.out
    clang main.c -std=c23 && ./a.out

    gcc main.c -std=c2x && ./a.out
    clang main.c -std=c2x && ./a.out
```
