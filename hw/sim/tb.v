// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 Quadrat
`timescale 1ns / 1ps

// Testbench: führt die echte Firmware auf dem Soft-Core aus.
// Zeitraffer: 1/100 s = 20000 Takte statt 120000.
module tb;
    localparam BIT = 104, TICK = 20000;

    reg clk = 0;
    always #5 clk = ~clk;

    reg  [2:0] tasten = 0;
    reg        rx = 1;
    wire       tx, cs, wr, data, piezo, falle;

    soc #(.TICK_DIV (TICK), .CLKS_PER_BIT (BIT)) dut (
        .clk (clk), .tasten (tasten), .uart_rx (rx), .uart_tx (tx),
        .lcd_cs (cs), .lcd_wr (wr), .lcd_data (data),
        .piezo (piezo), .falle (falle));

    integer fehler = 0, pruefungen = 0;

    task pruefe(input ok, input [8*48-1:0] text);
        begin
            pruefungen = pruefungen + 1;
            if (ok !== 1'b1) begin
                fehler = fehler + 1;
                $display("FEHLER: %0s", text);
            end else
                $display("ok      %0s", text);
        end
    endtask

    // LCD mithören
    reg [7:0]  lcd [0:63];
    reg [63:0] bits;
    integer    n = 0;
    always @(negedge cs) n = 0;
    always @(posedge wr) if (cs === 1'b0 && n < 64) begin
        bits[n] = data; n = n + 1;
    end
    always @(posedge cs) begin : uebernehmen
        integer i; reg [5:0] adr; reg [7:0] s;
        if (n == 17 && bits[0] === 1'b1 && bits[1] === 1'b0 && bits[2] === 1'b1) begin
            for (i = 0; i < 6; i = i + 1) adr[5 - i] = bits[3 + i];
            for (i = 0; i < 8; i = i + 1) s[i] = bits[9 + i];
            lcd[adr] = s;
        end
    end

    // UART empfangen
    reg [7:0] antwort [0:255];
    integer   anzahl = 0;
    always begin : empfang
        integer i; reg [7:0] b;
        @(negedge tx);
        repeat (BIT / 2) @(posedge clk);
        for (i = 0; i < 8; i = i + 1) begin
            repeat (BIT) @(posedge clk);
            b[i] = tx;
        end
        repeat (BIT) @(posedge clk);
        antwort[anzahl] = b;
        anzahl = anzahl + 1;
    end

    task sende(input [7:0] b);
        integer i;
        begin
            rx = 0; repeat (BIT) @(posedge clk);
            for (i = 0; i < 8; i = i + 1) begin
                rx = b[i]; repeat (BIT) @(posedge clk);
            end
            rx = 1; repeat (BIT) @(posedge clk);
        end
    endtask

    task warte_antwort(input integer bytes);
        integer t;
        begin
            t = 0;
            while (anzahl < bytes && t < 30 * TICK) begin
                @(posedge clk); t = t + 1;
            end
        end
    endtask

    // Protokoll 1: CRC-16/CCITT-FALSE über Version, Typ, Länge, Nutzdaten
    reg [15:0] crc;
    task sende_crc(input [7:0] b);
        integer i;
        begin
            crc = crc ^ {b, 8'h00};
            for (i = 0; i < 8; i = i + 1)
                crc = crc[15] ? ((crc << 1) ^ 16'h1021) : (crc << 1);
            sende(b);
        end
    endtask

    task kopf(input [7:0] typ, input [7:0] laenge);
        begin
            crc = 16'hFFFF;
            sende(8'hA5); sende_crc(8'h01); sende_crc(typ); sende_crc(laenge);
        end
    endtask

    task ende;
        begin
            sende(crc[7:0]); sende(crc[15:8]);
        end
    endtask

    task zeit_lesen;
        begin
            anzahl = 0;
            kopf(8'h02, 8'd0); ende;
            warte_antwort(12);
        end
    endtask

    initial begin : ablauf
        integer i, sekunde;

        // Selbsttest: alle Segmente an
        i = 0;
        while (lcd[0] !== 8'hFF && i < 50 * TICK) begin
            @(posedge clk); i = i + 1;
        end
        pruefe(lcd[0] === 8'hFF && lcd[10] === 8'hFF, "Selbsttest: alle Segmente an");
        repeat (110 * TICK) @(posedge clk);

        // ZEIT_SETZEN 15.06.2027 13:37:42
        anzahl = 0;
        kopf(8'h01, 8'd6);
        sende_crc(8'd27); sende_crc(8'd6);  sende_crc(8'd15);
        sende_crc(8'd13); sende_crc(8'd37); sende_crc(8'd42);
        ende;
        warte_antwort(6);
        pruefe(anzahl == 6 && antwort[0] === 8'hA5 && antwort[2] === 8'h81,
               "ZEIT_SETZEN wird bestaetigt");

        repeat (5 * TICK) @(posedge clk);
        pruefe(lcd[10] === 8'h60 && lcd[8] === 8'hFA, "Anzeige Stunde 13.");
        pruefe(lcd[6] === 8'h7A && lcd[4] === 8'hF0, "Anzeige Minute 37.");

        zeit_lesen;
        pruefe(anzahl == 12 && antwort[2] === 8'h82 && antwort[7] === 8'd13
               && antwort[8] === 8'd37, "ZEIT_LESEN liefert 13:37");
        sekunde = antwort[9];
        repeat (110 * TICK) @(posedge clk);
        zeit_lesen;
        pruefe(antwort[9] > sekunde, "die Uhr laeuft weiter");

        // Taste A: Datum
        tasten = 3'b001; repeat (5 * TICK) @(posedge clk);
        tasten = 3'b000; repeat (5 * TICK) @(posedge clk);
        pruefe(lcd[10] === 8'h60 && lcd[8] === 8'hDB, "Datum Tag 15.");
        pruefe(lcd[6] === 8'h7D && lcd[4] === 8'hDF, "Datum Monat 06.");
        pruefe(lcd[2] === 8'h3E && lcd[0] === 8'h70, "Datum Jahr 27");

        // Längster Rahmen am Stück (Meldung mit 64 Zeichen, 71 Byte)
        anzahl = 0;
        kopf(8'h03, 8'd65);
        sende_crc(8'h00);
        for (i = 0; i < 64; i = i + 1) sende_crc(8'h41 + (i % 26));
        ende;
        warte_antwort(6);
        pruefe(anzahl == 6 && antwort[2] === 8'h83, "Meldung mit 64 Zeichen");

        // Zwei Anfragen ohne Pause: die zweite wartet im Puffer, während
        // die Firmware die erste beantwortet
        anzahl = 0;
        kopf(8'h02, 8'd0); ende;
        kopf(8'h06, 8'd0); ende;
        warte_antwort(23);
        pruefe(anzahl == 23 && antwort[2] === 8'h82 && antwort[14] === 8'h86,
               "zwei Anfragen hintereinander");

        pruefe(falle === 1'b0, "CPU ohne Trap");
        $display("%0d Pruefungen, %0d Fehler", pruefungen, fehler);
        $finish;
    end

    // Notbremse
    initial begin
        repeat (600 * TICK) @(posedge clk);
        $display("FEHLER: Zeitlimit (CPU Trap = %b)", falle);
        $finish;
    end
endmodule
