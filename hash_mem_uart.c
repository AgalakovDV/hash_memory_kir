#include <stdio.h>

#define INTERFACE_RESERVED 768
#define OCUPIED_BOX 0x8000
#define PRIMARY_NUM 811
#define ID_FREE_BOXES 0

typedef unsigned short uint16_t;
typedef unsigned int uint32_t;

typedef struct {
    uint16_t key;
    uint16_t valueId;
} cacheStruct;

typedef struct {
    uint16_t isOccupied : 1; // свободна ячейка в хэш таблице или нет
    uint16_t uartId : 1;     // номер UART'а (0,1)
    uint16_t devAddress : 8; // адрес устройства (0 - 255)
    uint16_t channelId : 6;  // номер канала (0-63)
} cacheKey;

typedef union {
    cacheKey keyStruct;
    uint16_t keyNum;
} ConverterKey;

/**
 * Структура ячейки кэша
 * 
 * ConverterKey key     - ключ
 * uint16_t indexBox    - значение (индекс ячейки в таблице H для записи)
 * 
 */
typedef struct {
    ConverterKey key;
    uint16_t indexBox;
} CacheStruct;

// кэш (хранит индексы нужных ячеек памяти)
CacheStruct cache_array[INTERFACE_RESERVED];


/**
 * Функция для преобразования ключа в uint16_t
 * 
 * IN:
 *          ConverterKey* cKey  - указатель на объединение структуры ключа и uint16_t
 *          cacheKey* pKey      - указатель на структуру ключа
 * 
 * OUT: 
 *          uint16_t codeError  - код ошибки (0 - ошибок не было)
 */
uint16_t CreateConverterKey(ConverterKey* cKey, cacheKey* pKey){
    if (!pKey || !cKey){
        return 1;
    }
    cKey->keyStruct.isOccupied = pKey->isOccupied;
    cKey->keyStruct.uartId = pKey->uartId;
    cKey->keyStruct.devAddress = pKey->devAddress;
    cKey->keyStruct.channelId = pKey->channelId;
    return 0;
}

/**
 * Функция для печати ключа в виде структуры
 * 
 * IN:
 *          cacheKey* pKey      - указатель на структуру ключа
 * 
 * OUT: 
 *          void
 */
void PrintKey(cacheKey* pKey){
    if (pKey){
        printf("\nKEY is [\n\tkey is occupied: ");
        if (pKey->isOccupied)
            printf("TRUE");
        else
            printf("FALSE");
        
        printf("\n\tkey uart: %d", pKey->uartId);
        printf("\n\tkey devAddress: %d", pKey->devAddress);
        printf("\n\tkey channelId: %d\n]\n", pKey->channelId);
    }
}

/**
 *   Функция для получения ключа по трем параметрам - uart, адрес rs-устройства
 * и номер канала устройства
 *
 *   IN:
 *           uint16_t uartId         - номер UART (0, 1)
 *           uint16_t devAddress     - адрес устройства (0 - 255)
 *           uint16_t channelId      - номер канала (0-63)
 *           cacheKey* key           - указатель на ключ
 *   OUT:
 *           uint16_t codeError      - код ошибки (0 - ошибок не было)
 */
uint16_t GetKey(uint16_t uartId, uint16_t devAddress, uint16_t channelId,
                cacheKey *key) {
    if (!key)
        return 1;
    key->isOccupied = 1;
    key->uartId = uartId;
    key->devAddress = devAddress;
    key->channelId = channelId;
    return 0;
}

/**
 * Функция для получения хэша (индекса массива) по ключу
 * 
 * IN:
 *          uint32_t key             - ключ
 *          uint16_t sizeHashTable   - размер массива
 * 
 * OUT: 
 *          uint16_t hash           - хэш ключа
 */
uint16_t GetHashId(uint32_t key, uint16_t sizeHashTable) {
    printf("\nGetHashId\n");
    printf("key:\t%d\n", key);
    return (uint16_t)(key * PRIMARY_NUM % sizeHashTable);
}


/**
 * Функция для тестирования работы алгоритма
 * 
 * IN:
 *          uint16_t uartId         - номер UART (0, 1)
 *          uint16_t devAddress     - адрес устройства (0 - 255)
 *          uint16_t channelId      - номер канала (0-63)
 *          cacheKey* key           - указатель на ключ
 * OUT:
 *          int codeError           - код ошибки (0 - ошибок не было)
 */
int CacheCreate(uint16_t uartId, uint16_t devAddress, uint16_t channelId, uint32_t ptrId) {
    printf("CacheCreate\n");
    cacheKey key;
    uint16_t error = GetKey(uartId, devAddress, channelId, &key);
    printf("\nerror:\t%d", error);
    if (error){
        return error;
    }
    PrintKey(&key);
    ConverterKey cKey;
    error = CreateConverterKey(&cKey, &key);
    printf("\nerror:\t%d", error);
    if (error)
        return error;
    PrintKey(&cKey.keyStruct);
    uint16_t hashId = GetHashId((uint32_t)cKey.keyNum, INTERFACE_RESERVED / 2);
    printf("\nhash id of key:\t%d", hashId);
    //uint16_t memHash = hashId; // запомним хэш
    // если ячейка занята, либо это нулевая ячейка (которая хранит число свободных ячеек)
    while (ID_FREE_BOXES == hashId || cache_array[hashId].key.keyStruct.isOccupied){
        if (cache_array[ID_FREE_BOXES].indexBox == 0){
            break;
        }
        // циклично сдвигаемся на одну ячейку вправо
        hashId = (hashId + 1) % INTERFACE_RESERVED;
    }
    if (cache_array[ID_FREE_BOXES].indexBox > 0){
        cache_array[ID_FREE_BOXES].indexBox--; // уменьшаем общее число ссвободных ячеек
        cache_array[hashId].indexBox = ptrId;
        cache_array[hashId].key.keyNum = cKey.keyNum;
    }
    return 0;
}

int main(){
    printf("Hello, World!\n");
    cache_array[ID_FREE_BOXES].indexBox = INTERFACE_RESERVED - 1; //запоминаем общее число свободных ячеек
    cache_array[ID_FREE_BOXES].key.keyNum = INTERFACE_RESERVED;
    int i;
    for (i = ID_FREE_BOXES + 1; i < INTERFACE_RESERVED; ++i){ // обнуление
        cache_array[i].key.keyNum = 0;
    }

    CacheCreate(0, 3, 2, 13);
}