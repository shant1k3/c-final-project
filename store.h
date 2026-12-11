#ifndef STORE_H
#define STORE_H
#define COMMAND_LENGTH 9
#define FILENAME_LENGTH 129
#define LINE_LENGTH 131

#define MAX_CARTS 10
#define MAX_CART_ITEMS 100

#define ID_LENGTH 16
#define NAME_LENGTH 32

typedef struct Batch {
    int id;
    int quantity;
    int unit_cost;
    struct Batch *next;
} Batch;

typedef struct Product {
    char id[ID_LENGTH];
    char name[NAME_LENGTH];
    int price;
    Batch *batches;
    Batch *last_batch;
    struct Product *next;
} Product;

typedef struct CartItem {
    Product *product;
    int quantity;
} CartItem;

typedef struct Cart {
    char id[ID_LENGTH];
    int active;
    CartItem items[MAX_CART_ITEMS];
    int item_count;
} Cart;

typedef struct Promotion {
    int active;
    char product_a[ID_LENGTH];
    int required_a;
    char product_b[ID_LENGTH];
    int percent_b;
} Promotion;

typedef struct Store {
    Product *products;
    Cart carts[MAX_CARTS];
    Promotion promotion;
    int next_batch_id;
    int revenue;
    int cogs;
    int gift_cost;
} Store;

Product *find_product(const Store *store, const char *id);
Product *insert_product(Store *store, const char *id, const char *name);
void append_batch(Product *product, int id, int quantity, int unit_cost);

void store_init(Store *store);
void store_free(Store *store);

void store_import(Store *store, const char *filename);
void store_set_price(Store *store, const char *product_id, int price);
void store_set_promotion(Store *store, const char *product_a, int required_a,const char *product_b, int percent_b);
void store_create_cart(Store *store, const char *cart_id);
void store_add_to_cart(Store *store, const char *cart_id,const char *product_id, int quantity);
void store_checkout(Store *store, const char *cart_id);
void store_query(const Store *store, const char *product_id);
void store_report(const Store *store);
void store_save(const Store *store, const char *filename);
void store_load(Store *store, const char *filename);

#endif
