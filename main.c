#include <stdio.h>
#include <string.h>

#include "store.h"

int main(void) {
    Store store;
    char line[LINE_LENGTH];
    char command[COMMAND_LENGTH];
    char filename[FILENAME_LENGTH];
    char id1[ID_LENGTH];
    char id2[ID_LENGTH];
    int number1;
    int number2;

    store_init(&store);

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (sscanf(line, "%8s", command) != 1) {
            continue;
        }

        if (strcmp(command, "IMPORT") == 0) {
            sscanf(line, "%*s %128s", filename);
            store_import(&store, filename);

        } else if (strcmp(command, "PRICE") == 0) {
            sscanf(line, "%*s %15s %d", id1, &number1);
            store_set_price(&store, id1, number1);

        } else if (strcmp(command, "PROMO") == 0) {
            sscanf(line, "%*s %15s %d %15s %d",
                   id1, &number1, id2, &number2);

            store_set_promotion(&store, id1, number1, id2, number2);
        } else if (strcmp(command, "CART") == 0) {
            sscanf(line, "%*s %15s", id1);
            store_create_cart(&store, id1);

        } else if (strcmp(command, "ADD") == 0) {
            sscanf(line, "%*s %15s %15s %d", id1, id2, &number1);
            store_add_to_cart(&store, id1, id2, number1);

        } else if (strcmp(command, "CHECKOUT") == 0) {
            sscanf(line, "%*s %15s", id1);
            store_checkout(&store, id1);

        } else if (strcmp(command, "QUERY") == 0) {
            sscanf(line, "%*s %15s", id1);
            store_query(&store, id1);

        } else if (strcmp(command, "REPORT") == 0) {
            store_report(&store);

        } else if (strcmp(command, "SAVE") == 0) {
            sscanf(line, "%*s %128s", filename);
            store_save(&store, filename);

        } else if (strcmp(command, "LOAD") == 0) {
            sscanf(line, "%*s %128s", filename);
            store_load(&store, filename);

        } else if (strcmp(command, "QUIT") == 0) {
            store_free(&store);
            printf("BYE\n");
            return 0;
        }
    }

    store_free(&store);
    return 0;
}
