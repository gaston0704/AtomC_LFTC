# Definește numele fișierului executabil
$EXECUTABLE = "program.exe"

# Compilează fișierele C
gcc -o $EXECUTABLE lexer.c main_parser.c utils.c parser.c ad.c vm.c at.c gc.c

# Verifică dacă compilarea a avut succes
if ($?) {
    Write-Host "Compilare reusita!"
    # Rulează executabilul
    & ".\$EXECUTABLE"
}
else {
    Write-Host "Compilare esuata!"
}