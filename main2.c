#include "mongoose.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PERIOD 5

double get_stock_price(const char *ticker) {
    return 100.0 + rand() % 100;  // Dummy prices
}

double calculate_sma(double *prices, int count) {
    double sum = 0;
    for (int i = 0; i < count; i++) sum += prices[i];
    return sum / count;
}

static void ev_handler(struct mg_connection *c, int ev, void *ev_data, void *fn_data) {
    if (ev == MG_EV_HTTP_MSG) {
        struct mg_http_message *hm = (struct mg_http_message *)ev_data;
        char ticker[64] = "";
        mg_http_get_var(&hm->query, "stock", ticker, sizeof(ticker));

        if (ticker[0] == '\0') {
            // Serve homepage without prediction
            mg_http_reply(c, 200, "Content-Type: text/html\r\n", R"(
                <!DOCTYPE html>
                <html>
                <head>
                    <title>Stock Bazzar</title>
                    <style>
                        /* your full CSS from original HTML here */
                        body {
                            background-image: url("stockmarket.jpg");
                            background-size: cover;
                            font-family: Arial, cursive;
                            color: white;
                            display: flex;
                            flex-direction: column;
                            align-items: center;
                            text-align: center;
                            height: 100vh;
                            overflow: auto;
                            position: relative;
                        }
                        body::before {
                            content: '';
                            position: absolute;
                            top: 0;
                            left: 0;
                            width: 100%;
                            height: 100%;
                            background: rgba(0, 0, 0, 0.4);
                            backdrop-filter: blur(10px);
                            z-index: -1;
                        }
                        header, footer {
                            background: rgba(0, 0, 0, 0.4);
                            width: 100%;
                            padding: 10px;
                            font-weight: bold;
                        }
                        footer { position: fixed; bottom: 0; }
                        .content {
                            max-width: 80%;
                            padding: 20px;
                            margin-top: 100px;
                            margin-bottom: 80px;
                        }
                        button {
                            padding: 10px;
                            background: #fff;
                            color: #000;
                            border-radius: 5px;
                            cursor: pointer;
                        }
                        #output {
                            background: rgba(255,255,255,0.1);
                            padding: 10px;
                            border-radius: 8px;
                            margin-top: 20px;
                            font-family: monospace;
                        }
                    </style>
                </head>
                <body>
                <header><img src='logo.png' height='30'> Stockbazzar</header>

                <footer><marquee>Sample Ticker Prices running here 💹</marquee></footer>

                <div class='content'>
                    <h2>📈 Stock Price Predictor</h2>
                    <label for='stock'>Select a stock:</label>
                    <select id='stock'>
                        <option value='AAPL'>AAPL</option>
                        <option value='Alphabet'>Alphabet</option>
                        <option value='Amazon'>Amazon</option>
                        <option value='Microsoft'>Microsoft</option>
                    </select>
                    <br>
                    <button onclick='predictStock()'>Predict Prices</button>
                    <div id='output'></div>
                </div>

                <script>
                    function predictStock() {
                        const stock = document.getElementById("stock").value;
                        fetch(`/predict?stock=${stock}`)
                            .then(res => res.text())
                            .then(data => {
                                document.getElementById("output").innerHTML = data;
                            })
                            .catch(() => {
                                document.getElementById("output").innerText = "Error fetching prediction.";
                            });
                    }
                </script>
                </body>
                </html>
            )");
        } else {
            // Generate dummy prices and calculate SMA
            double prices[MAX_PERIOD];
            for (int i = 0; i < MAX_PERIOD; i++) prices[i] = get_stock_price(ticker);
            double sma = calculate_sma(prices, MAX_PERIOD);

            // Respond with stock prediction result in HTML
            char response[1024];
            snprintf(response, sizeof(response),
                "<h3>Prediction for <strong>%s</strong></h3>"
                "<p>Current Price: <strong>$%.2f</strong></p>"
                "<p> %d‑Day SMA: <strong>$%.2f</strong></p>",
                ticker, prices[0], MAX_PERIOD, sma);

            mg_http_reply(c, 200, "Content-Type: text/html\r\n", "%s", response);
        }
    }
}

int main(void) {
    struct mg_mgr mgr;
    mg_mgr_init(&mgr);
    mg_http_listen(&mgr, "http://localhost:8080", ev_handler, NULL);
    printf("Server running at http://localhost:8080\n");

    for (;;) mg_mgr_poll(&mgr, 1000);
    mg_mgr_free(&mgr);
    return 0;
}
