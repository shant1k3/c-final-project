#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "store.h"

static void *checked_malloc(size_t size) {
    void *memory = malloc(size);
    if (memory == NULL) {
        exit(EXIT_FAILURE);
    }
    return memory;
}

Product *find_product(const Store *store, const char *id) {
    Product *product = store->products;
    while (product != NULL && strcmp(product->id, id) < 0) {
        product = product->next;
    }
    if (product != NULL && strcmp(product->id, id) == 0) {
        return product;
    }
    return NULL;
}

Product *insert_product(Store *store, const char *id, const char *name) {
    Product **link = &store->products;
    Product *product;

    while (*link != NULL && strcmp((*link)->id, id) < 0) {
        link = &(*link)->next;
    }
    if (*link != NULL && strcmp((*link)->id, id) == 0) {
        return *link;
    }

    product = checked_malloc(sizeof *product);
    strcpy(product->id, id);
    strcpy(product->name, name);
    product->price = -1;
    product->batches = NULL;
    product->last_batch = NULL;
    product->next = *link;
    *link = product;
    return product;
}

void append_batch(Product *product, int id, int quantity, int unit_cost) {
    Batch *batch = checked_malloc(sizeof *batch);
    batch->id = id;
    batch->quantity = quantity;
    batch->unit_cost = unit_cost;
    batch->next = NULL;

    if (product->last_batch == NULL) {
        product->batches = batch;
    } else {
        product->last_batch->next = batch;
    }
    product->last_batch = batch;
}

static int product_stock(const Product *product) {
    const Batch *batch;
    int total = 0;
    for (batch = product->batches; batch != NULL; batch = batch->next) {
        total += batch->quantity;
    }
    return total;
}

static int product_value(const Product *product) {
    const Batch *batch;
    int total = 0;
    for (batch = product->batches; batch != NULL; batch = batch->next) {
        total += batch->quantity * batch->unit_cost;
    }
    return total;
}

static int take_fifo(Product *product, int quantity) {
    int cost = 0;

    while (quantity > 0) {
        Batch *batch = product->batches;
        int taken = quantity < batch->quantity ? quantity : batch->quantity;

        cost += taken * batch->unit_cost;
        batch->quantity -= taken;
        quantity -= taken;

        if (batch->quantity == 0) {
            product->batches = batch->next;
            if (product->batches == NULL) {
                product->last_batch = NULL;
            }
            free(batch);
        }
    }
    return cost;
}

static void free_products(Product *products) {
    while (products != NULL) {
        Product *next_product = products->next;
        Batch *batch = products->batches;
        while (batch != NULL) {
            Batch *next_batch = batch->next;
            free(batch);
            batch = next_batch;
        }
        free(products);
        products = next_product;
    }
}


static Cart *find_cart(Store *store, const char *id) {

    for (int i = 0; i < MAX_CARTS; i++) {
        if (store->carts[i].active && strcmp(store->carts[i].id, id) == 0) {
            return &store->carts[i];
        }
    }
    return NULL;
}

static void close_cart(Cart *cart) {
    if (cart == NULL) {
        return;
    }

    cart->active = 0;
    cart->item_count = 0;
    cart->id[0] = '\0';
}


static void close_all_carts(Store *store) {
    for (int i = 0; i < MAX_CARTS; i++) {
        store->carts[i].active = 0;
        store->carts[i].item_count = 0;
        store->carts[i].id[0] = '\0';
    }
}


static int cart_quantity(const Cart *cart, const char *product_id) {

    for (int i = 0; i < cart->item_count; i++) {
        int comparison = strcmp(cart->items[i].product->id, product_id);

        if (comparison == 0) {
            return cart->items[i].quantity;
        }
        if (comparison > 0) {
            break;
        }
    }

    return 0;
}

static Product *choose_gift(const Store *store) {
    Product *product;
    Product *best = NULL;
    int best_margin = 0;

    for (product = store->products; product != NULL; product = product->next) {
        if (product->price >= 0 && product->batches != NULL) {
            int margin = product->price - product->batches->unit_cost;
            if (best == NULL || margin < best_margin) {
                best = product;
                best_margin = margin;
            }
        }
    }
    return best;
}

void store_init(Store *store) {
    store->products = NULL;

    close_all_carts(store);


    store->promotion.active = 0;
    store->promotion.product_a[0] = '\0';
    store->promotion.required_a = 0;
    store->promotion.product_b[0] = '\0';
    store->promotion.percent_b = 0;

    store->next_batch_id = 1;
    store->revenue = 0;
    store->cogs = 0;
    store->gift_cost = 0;
}

void store_free(Store *store) {
    close_all_carts(store);

    free_products(store->products);
    store->products = NULL;
}

void store_set_price(Store *store, const char *product_id, int price) {
    Product *product = find_product(store, product_id);
    if (product == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }
    product->price = price;
    printf("OK PRICE %s %d\n", product_id, price);
}

void store_set_promotion(Store *store, const char *product_a, int required_a,
                         const char *product_b, int percent_b) {
    store->promotion.active = 1;
    strcpy(store->promotion.product_a, product_a);
    store->promotion.required_a = required_a;
    strcpy(store->promotion.product_b, product_b);
    store->promotion.percent_b = percent_b;
    printf("OK PROMO\n");
}

void store_create_cart(Store *store, const char *cart_id) {
    int i;

    for (i = 0; i < MAX_CARTS; i++) {
        if (!store->carts[i].active) {
            strcpy(store->carts[i].id, cart_id);
            store->carts[i].active = 1;
            store->carts[i].item_count = 0;

            printf("OK CART %s\n", cart_id);
            return;
        }
    }
}

void store_add_to_cart(Store *store, const char *cart_id, const char *product_id, int quantity) {
    Cart *cart = find_cart(store, cart_id);
    Product *product;
    int position=0, i=0;


    if (cart == NULL) {
        printf("ERR NO_CART\n");
        return;
    }

    product = find_product(store, product_id);
    if (product == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }


    while (position < cart->item_count && strcmp(cart->items[position].product->id, product_id) < 0) {
        position++;
    }

        if (position < cart->item_count && strcmp(cart->items[position].product->id, product_id) == 0) {

        cart->items[position].quantity += quantity;

        printf("OK ADD %s %s %d\n",
               cart_id,
               product_id,
               cart->items[position].quantity);

        return;
    }

    for (i = cart->item_count; i > position; i--) {
        cart->items[i] = cart->items[i - 1];
    }

    cart->items[position].product = product;
    cart->items[position].quantity = quantity;
    cart->item_count++;

    printf("OK ADD %s %s %d\n", cart_id, product_id, quantity);

    
}

void store_checkout(Store *store, const char *cart_id) {
    Cart *cart = find_cart(store, cart_id);
    int promotion_applies = 0;
    int total = 0;
    int cost = 0;
    int requested_gifts;
    int given_gifts = 0;
    int checkout_gift_cost = 0;

    if (cart == NULL) {
        printf("ERR NO_CART\n");
        return;
    }

    for (int i = 0; i < cart->item_count; i++) {
        CartItem *item = &cart->items[i];

        if (item->product->price < 0) {
            printf("ERR NO_PRICE\n");
            close_cart(cart);
            return;
        }
        if (product_stock(item->product) < item->quantity) {
            printf("ERR INSUFFICIENT %s\n", item->product->id);
            close_cart(cart);
            return;
        }
    }

    if (store->promotion.active &&
        cart_quantity(cart, store->promotion.product_a) >=
            store->promotion.required_a) {
        promotion_applies = 1;
    }

    printf("RECEIPT %s\n", cart_id);
    for (int i = 0; i < cart->item_count; i++) {
        CartItem *item = &cart->items[i];
        int percent = 100;
        int subtotal;

        if (promotion_applies &&
            strcmp(item->product->id, store->promotion.product_b) == 0) {
            percent = store->promotion.percent_b;
        }
        subtotal = (item->product->price * item->quantity * percent + 50) / 100;
        total += subtotal;
        if (percent == 100) {
            printf("  %s x%d @%d = %d\n", item->product->id, item->quantity,
                   item->product->price, subtotal);
        } else {
            printf("  %s x%d @%d *%d%% = %d\n", item->product->id,
                   item->quantity, item->product->price, percent, subtotal);
        }
    }
    printf("TOTAL %d\n", total);

    for (int i = 0; i < cart->item_count; i++) {
        CartItem *item = &cart->items[i];
        cost += take_fifo(item->product, item->quantity);
    }
    printf("COST %d\n", cost);

    requested_gifts = total / 1000;
    while (given_gifts < requested_gifts) {
        Product *gift = choose_gift(store);
        int unit_cost;
        if (gift == NULL) {
            break;
        }
        unit_cost = gift->batches->unit_cost;
        take_fifo(gift, 1);
        checkout_gift_cost += unit_cost;
        given_gifts++;
        printf("GIFT %s @%d\n", gift->id, unit_cost);
    }
    if (given_gifts == 0) {
        printf("GIFT none\n");
    }
    if (given_gifts < requested_gifts) {
        printf("GIFT_SHORT %d\n", requested_gifts - given_gifts);
    }

    printf("PROFIT %d\n", total - cost - checkout_gift_cost);
    store->revenue += total;
    store->cogs += cost;
    store->gift_cost += checkout_gift_cost;
    close_cart(cart);
}

void store_query(const Store *store, const char *product_id) {
    Product *product = find_product(store, product_id);
    const Batch *batch;
    if (product == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }

    if (product->price < 0) {
        printf("QUERY %s %s price=none stock=%d\n",
               product->id, product->name, product_stock(product));
    } else {
        printf("QUERY %s %s price=%d stock=%d\n",
               product->id, product->name, product->price, product_stock(product));
    }
    for (batch = product->batches; batch != NULL; batch = batch->next) {
        printf("  #%d qty=%d cost=%d\n",
               batch->id, batch->quantity, batch->unit_cost);
    }
}

void store_report(const Store *store) {
    const Product *product;
    printf("REPORT\n");
    for (product = store->products; product != NULL; product = product->next) {
        int stock = product_stock(product);
        if (stock > 0) {
            printf("  %s stock=%d value=%d\n",
                   product->id, stock, product_value(product));
        }
    }
    printf("REVENUE %d\n", store->revenue);
    printf("COGS %d\n", store->cogs);
    printf("GIFTCOST %d\n", store->gift_cost);
    printf("PROFIT %d\n", store->revenue - store->cogs - store->gift_cost);
}

