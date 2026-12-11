#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "store.h"

static void trim_line_ending(char *line) {
    size_t length = strlen(line);
    while (length > 0 && (line[length - 1] == '\n' || line[length - 1] == '\r')) {
        line[--length] = '\0';
    }
}

void store_import(Store *store, const char *filename) {
    FILE *file = fopen(filename, "r");
    char line[131];
    int count = 0;

    if (file == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    while (fgets(line, sizeof line, file) != NULL) {
        char *name_marker;
        char *quantity_marker;
        char *cost_marker;
        char *name;
        int quantity;
        int unit_cost;
        Product *product;

        trim_line_ending(line);
        name_marker = strstr(line, "###");
        quantity_marker = strstr(name_marker + 3, "@@@");
        cost_marker = strstr(quantity_marker + 3, "&&&");
        *name_marker = '\0';
        *quantity_marker = '\0';
        *cost_marker = '\0';
        name = name_marker + 3;
        quantity = atoi(quantity_marker + 3);
        unit_cost = atoi(cost_marker + 3);

        product = insert_product(store, line, name);
        append_batch(product, store->next_batch_id, quantity, unit_cost);
        store->next_batch_id++;
        count++;
    }

    fclose(file);
    printf("OK IMPORT %d\n", count);
}

void store_save(const Store *store, const char *filename) {
    FILE *file = fopen(filename, "w");
    const Product *product;
    int product_count = 0;
    int batch_count = 0;

    if (file == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    for (product = store->products; product != NULL; product = product->next) {
        const Batch *batch;
        product_count++;
        for (batch = product->batches; batch != NULL; batch = batch->next) {
            batch_count++;
        }
    }

    fprintf(file, "NEXT_BATCH %d\n", store->next_batch_id);
    fprintf(file, "PRODUCTS %d\n", product_count);
    for (product = store->products; product != NULL; product = product->next) {
        fprintf(file, "%s %d\n", product->id, product->price);
        fprintf(file, "%s\n", product->name);
    }
    fprintf(file, "PROMO %d\n", store->promotion.active ? 1 : 0);
    if (store->promotion.active) {
        fprintf(file, "%s %d %s %d\n",
                store->promotion.product_a, store->promotion.required_a,
                store->promotion.product_b, store->promotion.percent_b);
    }
    fprintf(file, "TOTALS %d %d %d\n",
            store->revenue, store->cogs, store->gift_cost);
    fprintf(file, "BATCHES %d\n", batch_count);
    for (product = store->products; product != NULL; product = product->next) {
        const Batch *batch;
        for (batch = product->batches; batch != NULL; batch = batch->next) {
            fprintf(file, "%s %d %d %d\n", product->id, batch->id,
                    batch->quantity, batch->unit_cost);
        }
    }

    fclose(file);
    printf("OK SAVE\n");
}

void store_load(Store *store, const char *filename) {
    FILE *file = fopen(filename, "r");
    Store loaded = {0};
    char line[131];
    char id[ID_LENGTH];
    int count;
    int index;

    if (file == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }
    
    store_init(&loaded);

    fgets(line, sizeof line, file);
    sscanf(line, "NEXT_BATCH %d", &loaded.next_batch_id);

    fgets(line, sizeof line, file);
    sscanf(line, "PRODUCTS %d", &count);
    for (index = 0; index < count; index++) {
        int price;
        Product *product;
        fgets(line, sizeof line, file);
        sscanf(line, "%15s %d", id, &price);
        fgets(line, sizeof line, file);
        trim_line_ending(line);
        product = insert_product(&loaded, id, line);
        product->price = price;
    }

    fgets(line, sizeof line, file);
    sscanf(line, "PROMO %d", &count);
    if (count == 1) {
        loaded.promotion.active = 1;
        fgets(line, sizeof line, file);
        sscanf(line, "%15s %d %15s %d",
               loaded.promotion.product_a, &loaded.promotion.required_a,
               loaded.promotion.product_b, &loaded.promotion.percent_b);
    }

    fgets(line, sizeof line, file);
    sscanf(line, "TOTALS %d %d %d",
           &loaded.revenue, &loaded.cogs, &loaded.gift_cost);

    fgets(line, sizeof line, file);
    sscanf(line, "BATCHES %d", &count);
    for (index = 0; index < count; index++) {
        int batch_id;
        int quantity;
        int unit_cost;
        Product *product;
        fgets(line, sizeof line, file);
        sscanf(line, "%15s %d %d %d", id, &batch_id, &quantity, &unit_cost);
        product = find_product(&loaded, id);
        append_batch(product, batch_id, quantity, unit_cost);
    }

    fclose(file);
    store_free(store);
    *store = loaded;
    printf("OK LOAD\n");
}

