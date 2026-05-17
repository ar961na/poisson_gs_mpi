#!/bin/bash

EXECUTABLE="./build/poisson_gs"
CONFIG="./configs/config.json"
NP_LIST=(1 2 4 8)
RESULTS_DIR="results"

if [ ! -f "$EXECUTABLE" ]; then
    echo "Ошибка: $EXECUTABLE не найден. Соберите проект (make)."
    exit 1
fi
[ -n "$1" ] && CONFIG="$1"
if [ ! -f "$CONFIG" ]; then
    echo "Ошибка: конфигурационный файл '$CONFIG' не найден."
    exit 1
fi

TIMESTAMP=$(date +%Y%m%d_%H%M%S)
REPORT_DIR="$RESULTS_DIR/report_${TIMESTAMP}"
mkdir -p "$REPORT_DIR"
cp "$CONFIG" "$REPORT_DIR/config.json"

echo "=============================================="
echo " Тестирование: $CONFIG"
echo " Отчёт: $REPORT_DIR"
echo "=============================================="

REF_TIME=""
TIMES=()

for idx in "${!NP_LIST[@]}"; do
    NP="${NP_LIST[$idx]}"
    LOGFILE="$REPORT_DIR/log_np${NP}.txt"
    echo "[np=$NP] Запуск..."
    mpirun --oversubscribe -np "$NP" "$EXECUTABLE" "$CONFIG" > "$LOGFILE" 2>&1
    EXIT_CODE=$?
    if [ $EXIT_CODE -ne 0 ]; then
        echo "ОШИБКА (код $EXIT_CODE)"
        TIMES[$idx]="FAIL"
        continue
    fi

    TIME_VAL=$(awk '/^Time:/ {print $2}' "$LOGFILE")
    if [ -z "$TIME_VAL" ]; then
        echo "НЕ УДАЛОСЬ ИЗВЛЕЧЬ ВРЕМЯ"
        TIMES[$idx]="FAIL"
        continue
    fi

    echo "Время: ${TIME_VAL} сек."
    TIMES[$idx]="$TIME_VAL"

    if [ "$NP" -eq 1 ]; then
        REF_TIME="$TIME_VAL"
    fi

    if [ -f "solution.txt" ]; then
        mv "solution.txt" "$REPORT_DIR/solution_np${NP}.txt"
    fi
done

TABLE_FILE="$REPORT_DIR/speedup.txt"
{
    printf "NP   Time (s)     Speedup  Efficiency\n"
    printf "=======================================\n"
    for idx in "${!NP_LIST[@]}"; do
        NP="${NP_LIST[$idx]}"
        T="${TIMES[$idx]}"
        if [ "$T" = "FAIL" ] || [ -z "$T" ]; then
            printf "%-4s %-12s %-8s %-s\n" "$NP" "FAIL" "N/A" "N/A"
        else
            if [ "$NP" -eq 1 ]; then
                SPEEDUP="1.00"
                EFF="100.0%"
            else
                SPEEDUP=$(echo "scale=2; $REF_TIME / $T" | bc -l)
                EFF=$(echo "scale=1; 100 * $REF_TIME / ($T * $NP)" | bc -l)
                EFF="${EFF}%"
            fi
            printf "%-4s %-12s %-8s %-s\n" "$NP" "$T" "$SPEEDUP" "$EFF"
        fi
    done
} | tee "$TABLE_FILE"

echo ""
echo "Все результаты собраны в $REPORT_DIR"