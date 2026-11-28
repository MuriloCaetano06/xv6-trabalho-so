//Depende de types.h
//Por convenção da implementação do xv6, é responsabilidade da 
//função que usa o header incluir suas dependências na ordem correta.
typedef struct sysmem{
    uint64 freemem;     //memória livre
    uint64 allocmem;    //memória alocável
} sysmem;