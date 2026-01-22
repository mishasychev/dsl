main:
    li a7, 5              
    ecall                 
    mv s0, a0             
    
    mv a0, s0             
    jal factorial         
    mv s1, a0             
    
    li a0, 'f'
    li a7, 11
    ecall
    li a0, 'a'
    li a7, 11
    ecall
    li a0, 'c'
    li a7, 11
    ecall
    li a0, 't'
    li a7, 11
    ecall
    li a0, 'o'
    li a7, 11
    ecall
    li a0, 'r'
    li a7, 11
    ecall
    li a0, 'i'
    li a7, 11
    ecall
    li a0, 'a'
    li a7, 11
    ecall
    li a0, 'l'
    li a7, 11
    ecall
    li a0, '('
    li a7, 11
    ecall

    mv a0, s0
    li a7, 1
    ecall

    li a0, ')'
    li a7, 11
    ecall
    li a0, ' '
    li a7, 11
    ecall
    li a0, '='
    li a7, 11
    ecall
    li a0, ' '
    li a7, 11
    ecall

    mv a0, s1
    li a7, 1
    ecall

    li a0, 10
    li a7, 11
    ecall
    
    
    li a0, 0
    li a7, 93
    ecall

factorial:
    li t0, 1              
    li t1, 1              

    ble a0, t1, fact_done

fact_loop:
    addi t1, t1, 1        
    mul t0, t0, t1        
    blt t1, a0, fact_loop 

fact_done:
    mv a0, t0             
    ret
