// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 Quadrat
`timescale 1ns / 1ps

// UART 8N1 mit 128 Byte Empfangspuffer.
module uart #(parameter CLKS_PER_BIT = 104) (
    input  wire       clk,
    input  wire       resetn,
    input  wire       rx,
    output reg        tx,
    input  wire       senden,       // 1 Takt: tx_byte senden
    input  wire [7:0] tx_byte,
    output wire       tx_frei,
    input  wire       holen,        // 1 Takt: rx_byte verbraucht
    output reg  [7:0] rx_byte,
    output wire       rx_da
);
    // Senden: Startbit, 8 Datenbits (LSB zuerst), Stoppbit
    reg [9:0]  tx_schieb;
    reg [3:0]  tx_rest;
    reg [15:0] tx_takt;
    assign tx_frei = (tx_rest == 0);

    always @(posedge clk) begin
        if (!resetn) begin
            tx <= 1'b1; tx_rest <= 0; tx_takt <= 0; tx_schieb <= 10'h3FF;
        end else if (tx_rest == 0) begin
            tx <= 1'b1;
            if (senden) begin
                tx_schieb <= {1'b1, tx_byte, 1'b0};
                tx_rest   <= 10;
                tx_takt   <= 0;
            end
        end else begin
            tx <= tx_schieb[0];
            if (tx_takt == CLKS_PER_BIT - 1) begin
                tx_takt   <= 0;
                tx_schieb <= {1'b1, tx_schieb[9:1]};
                tx_rest   <= tx_rest - 1;
            end else
                tx_takt <= tx_takt + 1;
        end
    end

    // Empfang: in der Mitte jedes Bits abtasten
    reg [1:0]  rx_sync;
    reg        rx_aktiv;
    reg [3:0]  rx_bit;
    reg [15:0] rx_takt;
    reg [7:0]  rx_schieb;
    reg [7:0]  puffer [0:127];
    reg [7:0]  wr, wr_alt, rd;

    wire voll = (wr[6:0] == rd[6:0]) && (wr[7] != rd[7]);
    assign rx_da = (rd != wr_alt);  // wr_alt: Daten sind sicher gelesen

    always @(posedge clk) begin
        rx_byte <= puffer[rd[6:0]];
        if (!resetn) begin
            rx_sync <= 2'b11; rx_aktiv <= 0; rx_bit <= 0; rx_takt <= 0;
            wr <= 0; wr_alt <= 0; rd <= 0;
        end else begin
            rx_sync <= {rx_sync[0], rx};
            wr_alt  <= wr;
            if (holen && rx_da)
                rd <= rd + 1;
            if (!rx_aktiv) begin
                if (!rx_sync[1]) begin
                    rx_aktiv <= 1; rx_bit <= 0; rx_takt <= CLKS_PER_BIT / 2;
                end
            end else if (rx_takt != 0) begin
                rx_takt <= rx_takt - 1;
            end else begin
                rx_takt <= CLKS_PER_BIT - 1;
                if (rx_bit == 0) begin
                    if (rx_sync[1]) rx_aktiv <= 0;   // nur eine Störung
                    else rx_bit <= 1;
                end else if (rx_bit <= 8) begin
                    rx_schieb <= {rx_sync[1], rx_schieb[7:1]};
                    rx_bit    <= rx_bit + 1;
                end else begin
                    rx_aktiv <= 0;
                    if (rx_sync[1] && !voll) begin   // Stoppbit gültig
                        puffer[wr[6:0]] <= rx_schieb;
                        wr <= wr + 1;
                    end
                end
            end
        end
    end
endmodule
