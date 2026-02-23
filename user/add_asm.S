.data
    nums_ask_msg:   .asciz "Enter two numbers: "
    result_msg:     .asciz "Sum: %d\n"
    fmt_debug_msg:  .asciz "|%s|\n"
    err_read_msg:   .asciz "Error: Read failed or EOF\n"
    err_empty_msg:  .asciz "No input provided\n"
    err_fmt_msg:    .asciz "Error: invalid format. Expected format: 'num1 num2'\n"
    err_ovf_msg:    .asciz "Error: Buffer overflow. Input is too long.\n"
    err_char_msg:   .asciz "Error: Invalid character (not a digit or space)\n"

.bss
    buffer: .space 256

.text
.global main
main:
    addi sp, sp, -32
    sd ra, 24(sp)
    sd s0, 16(sp)
    sd s1, 8(sp)

    la a0, nums_ask_msg
    call printf

    la a0, buffer
    li a1, 256
    call gets

    beqz a0, err_read

    la t0, buffer
    lb t1, 0(t0)
    li t2, 10
    beq t1, t2, err_empty
    beqz t1, err_empty

    la t0, buffer
    li t3, 0

strip_loop:
    lb t1, 0(t0)
    beqz t1, check_ovf
    li t2, 10
    beq t1, t2, found_n
    addi t0, t0, 1
    addi t3, t3, 1
    j strip_loop

check_ovf:
    li t4, 255
    beq t3, t4, err_ovf
    j after_strip

found_n:
    sb zero, 0(t0)

after_strip:
    la a0, fmt_debug_msg
    la a1, buffer
    call printf

    la t0, buffer
    li t5, 0
    la t6, buffer

validate_loop:
    lb t1, 0(t0)
    beqz t1, end_validate

    li t2, 32
    beq t1, t2, is_space

is_digit:
    li t2, 48
    blt t1, t2, err_char
    li t2, 57
    bgt t1, t2, err_char
    j next_char

is_space:
    addi t5, t5, 1
    li t2, 32
    bgt t1, t2, err_fmt
    mv t6, t0

next_char:
    addi t0, t0, 1
    j validate_loop

end_validate:
    li t2, 1
    bne t5, t2, err_fmt
    
    la t2, buffer
    beq t6, t2, err_fmt

    lb t1, 1(t6)
    beqz t1, err_fmt

    sb zero, 0(t6)

    la s1, buffer
    addi s2, t6, 1

    mv a0, s1
    call atoi
    mv s1, a0

    mv a0, s2
    call atoi
    
    add a1, s1, a0

    la a0, result_msg
    call printf

    li t4, 0
    j finish


err_read:
    la a1, err_read_msg
    j print_err
err_empty:
    la a1, err_empty_msg
    j print_err
err_fmt:
    la a1, err_fmt_msg
    j print_err
err_ovf:
    la a1, err_ovf_msg
    j print_err
err_char:
    la a1, err_char_msg
    j print_err

print_err:
    li a0, 2
    call fprintf
    li t4, 1

finish:
    ld ra, 24(sp)
    ld s1, 16(sp)
    ld s2, 8(sp)
    addi sp, sp, 32

    mv a0, t4
    call exit
