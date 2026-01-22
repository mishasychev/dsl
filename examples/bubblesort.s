main:
    # Read array size N
    li a7, 5              # syscall 5 = read_int
    ecall
    mv s0, a0             # s0 = n (array size)
    
    # Read N array elements
    li s1, 0              # s1 = i = 0
    lui s2, 1             # s2 = 4096 (array base address = 1 << 12)
    
read_loop:
    bge s1, s0, read_done
    
    # Read element
    li a7, 5
    ecall
    
    # Store in array: arr[i] = a0
    slli t0, s1, 2        # t0 = i * 4 (word offset)
    add t0, s2, t0        # t0 = &arr[i]
    sw a0, 0(t0)          # arr[i] = input
    
    addi s1, s1, 1        # i++
    j read_loop

read_done:
    # Bubble sort
    mv a0, s2             # array base
    mv a1, s0             # array size
    jal bubble_sort
    
    # Print sorted array
    mv a0, s2             # array base
    mv a1, s0             # array size
    jal print_array
    
    # Exit
    li a0, 0
    li a7, 93
    ecall

bubble_sort:
    addi sp, sp, -16
    sw ra, 12(sp)
    sw s0, 8(sp)
    sw s1, 4(sp)
    sw s2, 0(sp)
    
    mv s0, a0             # s0 = arr
    mv s1, a1             # s1 = n
    
    # Outer loop: for i = 0 to n-1
    li t0, 0              # t0 = i
outer_loop:
    addi t1, s1, -1       # t1 = n - 1
    bge t0, t1, sort_done
    
    # Inner loop: for j = 0 to n-i-1
    li t2, 0              # t2 = j
    sub t3, s1, t0        # t3 = n - i
    addi t3, t3, -1       # t3 = n - i - 1
    
inner_loop:
    bge t2, t3, inner_done
    
    # Load arr[j] and arr[j+1]
    slli t4, t2, 2        # t4 = j * 4
    add t4, s0, t4        # t4 = &arr[j]
    lw t5, 0(t4)          # t5 = arr[j]
    lw t6, 4(t4)          # t6 = arr[j+1]
    
    # if arr[j] > arr[j+1], swap
    ble t5, t6, no_swap
    
    # Swap
    sw t6, 0(t4)          # arr[j] = arr[j+1]
    sw t5, 4(t4)          # arr[j+1] = arr[j]
    
no_swap:
    addi t2, t2, 1        # j++
    j inner_loop
    
inner_done:
    addi t0, t0, 1        # i++
    j outer_loop
    
sort_done:
    lw s2, 0(sp)
    lw s1, 4(sp)
    lw s0, 8(sp)
    lw ra, 12(sp)
    addi sp, sp, 16
    ret

print_array:
    addi sp, sp, -16
    sw ra, 12(sp)
    sw s0, 8(sp)
    sw s1, 4(sp)
    sw s2, 0(sp)
    
    mv s0, a0             # s0 = arr
    mv s1, a1             # s1 = n
    li s2, 0              # s2 = i
    
print_loop:
    bge s2, s1, print_done
    
    # Load and print arr[i]
    slli t0, s2, 2        # t0 = i * 4
    add t0, s0, t0        # t0 = &arr[i]
    lw a0, 0(t0)          # a0 = arr[i]
    li a7, 1              # print_int
    ecall
    
    # Print space
    li a0, ' '
    li a7, 11
    ecall
    
    addi s2, s2, 1        # i++
    j print_loop
    
print_done:
    # Print newline
    li a0, 10
    li a7, 11
    ecall
    
    lw s2, 0(sp)
    lw s1, 4(sp)
    lw s0, 8(sp)
    lw ra, 12(sp)
    addi sp, sp, 16
    ret
