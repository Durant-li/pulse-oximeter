# CPLD UART Receiver Snapshot

`rtl/aaa_uart_receiver.v` is the preserved receive-side UART state machine from
the team project. The RTL expects an external clock already related to the UART
bit period; its internal counters implement eight ticks per data bit.

The file is useful for understanding the finite-state-machine and shift-register
logic, but it is not a complete CPLD design. The archive did not contain the
top level, baud clock divider, BCD/seven-segment pipeline, constraints, Quartus
project files, or testbench.

The original module name `aaa` is retained to avoid inventing an unverified
integration change.
