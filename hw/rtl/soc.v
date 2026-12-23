// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 Quadrat
`timescale 1ns / 1ps

// WATCH95OS Soft-Core: PicoRV32 + 8 KB Block-RAM + Peripherie.
// Speicherkarte: watch95os/docs/speicherkarte.md
module soc #(
    parameter TICK_DIV     = 120000,   // Takte je 1/100 s bei 12 MHz
    parameter CLKS_PER_BIT = 104,      // 115200 Baud bei 12 MHz
    parameter TON_HALB     = 3000,     // 2 kHz bei 12 MHz
    parameter HEX          = "build/firmware.hex"
) (
    input  wire       clk,
    input  wire [2:0] tasten,          // 1 = gedrückt
    input  wire       uart_rx,
    output wire       uart_tx,
    output wire       lcd_cs,
    output wire       lcd_wr,
    output wire       lcd_data,
    output reg        piezo,
    output wire       falle            // CPU steht (Fehler)
);
    reg [5:0] start = 0;
    wire resetn = &start;
    always @(posedge clk)
        if (!resetn) start <= start + 1;

    wire        mem_valid;
    wire [31:0] mem_addr, mem_wdata;
    wire [3:0]  mem_wstrb;
    reg         mem_ready;
    wire [31:0] mem_rdata;

    picorv32 #(
        .ENABLE_COUNTERS (0),
        .BARREL_SHIFTER  (1),
        .PROGADDR_RESET  (32'h0000_0000)
    ) cpu (
        .clk (clk), .resetn (resetn), .trap (falle),
        .mem_valid (mem_valid), .mem_instr (), .mem_ready (mem_ready),
        .mem_addr (mem_addr), .mem_wdata (mem_wdata),
        .mem_wstrb (mem_wstrb), .mem_rdata (mem_rdata),
        .pcpi_wr (1'b0), .pcpi_rd (32'b0), .pcpi_wait (1'b0),
        .pcpi_ready (1'b0), .irq (32'b0)
    );

    // Ein Zugriff dauert zwei Takte; "neu" ist der erste davon.
    wire neu   = resetn && mem_valid && !mem_ready;
    wire ist_io  = (mem_addr[31:28] == 4'h1);
    wire ist_ram = (mem_addr[31:13] == 0);
    wire schreibt = |mem_wstrb;

    always @(posedge clk)
        mem_ready <= neu;

    // RAM mit Firmware als Startinhalt
    reg [31:0] ram [0:2047];
    reg [31:0] ram_q;
    initial $readmemh(HEX, ram);

    wire [10:0] wort = mem_addr[12:2];
    always @(posedge clk) begin
        if (neu && ist_ram) begin
            if (mem_wstrb[0]) ram[wort][7:0]   <= mem_wdata[7:0];
            if (mem_wstrb[1]) ram[wort][15:8]  <= mem_wdata[15:8];
            if (mem_wstrb[2]) ram[wort][23:16] <= mem_wdata[23:16];
            if (mem_wstrb[3]) ram[wort][31:24] <= mem_wdata[31:24];
        end
        ram_q <= ram[wort];
    end

    // Peripherie
    reg [31:0] tick100 = 0;
    reg [31:0] teiler  = 0;
    always @(posedge clk)
        if (teiler == TICK_DIV - 1) begin
            teiler <= 0; tick100 <= tick100 + 1;
        end else
            teiler <= teiler + 1;

    reg [2:0] tasten_1, tasten_2;
    always @(posedge clk) begin
        tasten_1 <= tasten;
        tasten_2 <= tasten_1;
    end

    reg [2:0] lcd;                      // Bit 0 CS, 1 WR, 2 DATA
    reg       ton_an;
    reg [15:0] ton_takt;
    assign {lcd_data, lcd_wr, lcd_cs} = lcd;

    wire       io_wr = neu && ist_io && schreibt;
    wire       io_rd = neu && ist_io && !schreibt;
    wire [2:0] reg_nr = mem_addr[4:2];

    always @(posedge clk) begin
        if (!resetn) begin
            lcd <= 3'b011; ton_an <= 0;
        end else begin
            if (io_wr && reg_nr == 2) lcd    <= mem_wdata[2:0];
            if (io_wr && reg_nr == 3) ton_an <= mem_wdata[0];
        end
        if (!ton_an) begin
            piezo <= 0; ton_takt <= 0;
        end else if (ton_takt == TON_HALB - 1) begin
            piezo <= ~piezo; ton_takt <= 0;
        end else
            ton_takt <= ton_takt + 1;
    end

    wire       tx_frei, rx_da;
    wire [7:0] rx_byte;
    uart #(.CLKS_PER_BIT (CLKS_PER_BIT)) seriell (
        .clk (clk), .resetn (resetn), .rx (uart_rx), .tx (uart_tx),
        .senden (io_wr && reg_nr == 4), .tx_byte (mem_wdata[7:0]),
        .tx_frei (tx_frei),
        .holen (io_rd && reg_nr == 4), .rx_byte (rx_byte), .rx_da (rx_da)
    );

    reg [31:0] io_q;
    always @(posedge clk)
        case (reg_nr)
            3'd0:    io_q <= tick100;
            3'd1:    io_q <= {29'b0, tasten_2};
            3'd4:    io_q <= {24'b0, rx_byte};
            3'd5:    io_q <= {30'b0, tx_frei, rx_da};
            default: io_q <= 0;
        endcase

    assign mem_rdata = ist_io ? io_q : ram_q;
endmodule
