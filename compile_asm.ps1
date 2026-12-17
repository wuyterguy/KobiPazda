$input_name  = $args[0]
$output_name = $args[1]

#g++ assembler.c -o assembler.exe

#if ($LastExitCode -eq 0) {
    .\assembler.exe "$input_name" "$output_name"
#}
