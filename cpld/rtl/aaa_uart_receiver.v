module aaa (
    input wire clk,
    input wire rst_n,
    input wire rx,
    output reg [7:0] data_out,
    output reg data_valid,
    output reg shift_en
);


    localparam IDLE       = 3'd0;
    localparam START_CHK  = 3'd1;
    localparam WAIT_MID   = 3'd2;
    localparam SAMPLE     = 3'd3;
    localparam STOP_BIT   = 3'd4;
    localparam DONE       = 3'd5;

    reg [2:0] state, next_state;
    reg [3:0] clk_counter;
    reg [2:0] bit_counter;
    reg [7:0] shift_reg;
    reg [2:0] start_counter;


    reg rx_d1, rx_d2;
    wire rx_negedge;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            rx_d1 <= 1'b1;
            rx_d2 <= 1'b1;
        end else begin
            rx_d1 <= rx;
            rx_d2 <= rx_d1;
        end
    end

    assign rx_negedge = rx_d2 & ~rx_d1;


    always @(posedge clk or negedge rst_n) begin
        if (!rst_n)
            state <= IDLE;
        else
            state <= next_state;
    end


    always @(*) begin
        next_state = state;
        case (state)
            IDLE: begin
                if (rx_negedge)
                    next_state = START_CHK;
            end

            START_CHK: begin
                if (start_counter >= 3'd3 && rx_d1 == 1'b0)
                    next_state = WAIT_MID;
                else if (rx_d1 == 1'b1)
                    next_state = IDLE;
            end

            WAIT_MID: begin
                if (clk_counter >= 4'd3)
                    next_state = SAMPLE;
            end

            SAMPLE: begin
                if (bit_counter >= 3'd7 && clk_counter >= 4'd7)
                    next_state = STOP_BIT;
            end

            STOP_BIT: begin
                if (clk_counter >= 4'd7)
                    next_state = DONE;
            end

            DONE: begin
                next_state = IDLE;
            end

            default: next_state = IDLE;
        endcase
    end

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n)
            start_counter <= 3'd0;
        else if (state == IDLE)
            start_counter <= 3'd0;
        else if (state == START_CHK) begin
            if (rx_d1 == 1'b0)
                start_counter <= start_counter + 1'b1;
            else
                start_counter <= 3'd0;
        end
    end

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n)
            clk_counter <= 4'd0;
        else if (state == IDLE || state == START_CHK)
            clk_counter <= 4'd0;
        else if (state == WAIT_MID) begin
            if (clk_counter >= 4'd3)
                clk_counter <= 4'd0;
            else
                clk_counter <= clk_counter + 1'b1;
        end
        else if (state == SAMPLE || state == STOP_BIT) begin
            if (clk_counter >= 4'd7)
                clk_counter <= 4'd0;
            else
                clk_counter <= clk_counter + 1'b1;
        end
    end


    always @(posedge clk or negedge rst_n) begin
        if (!rst_n)
            bit_counter <= 3'd0;
        else if (state == IDLE)
            bit_counter <= 3'd0;
        else if (state == SAMPLE && clk_counter == 4'd7)
            bit_counter <= bit_counter + 1'b1;
    end

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n)
            shift_reg <= 8'd0;
        else if (state == SAMPLE && clk_counter == 4'd3) begin
            shift_reg <= {rx_d1, shift_reg[7:1]};
        end
    end


    always @(posedge clk or negedge rst_n) begin
        if (!rst_n)
            shift_en <= 1'b0;
        else if (state == SAMPLE && clk_counter == 4'd3)
            shift_en <= 1'b1;
        else
            shift_en <= 1'b0;
    end


    always @(posedge clk or negedge rst_n) begin
        if (!rst_n)
            data_out <= 8'd0;
        else if (state == DONE)
            data_out <= shift_reg;
    end

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n)
            data_valid <= 1'b0;
        else if (state == DONE)
            data_valid <= 1'b1;
        else
            data_valid <= 1'b0;
    end

endmodule
