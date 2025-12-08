# Dummy Interpreter para RiverD LWAS

El `dummy_interpreter` es un componente fundamental del sistema RiverD LWAS que permite ejecutar workers escritos en cualquier lenguaje que compile a binario nativo. Actúa como una capa de abstracción entre el servidor RiverD y los workers binarios.

## Funcionalidad

El dummy interpreter permite a RiverD LWAS ejecutar workers que no son scripts interpretados (como PHP, Python o Perl), sino binarios compilados directamente (como programas en C, C++, Pascal, Rust, etc.).

## Cómo funciona

1. **Recepción de argumentos**: El dummy interpreter recibe como argumentos:
   - Ruta al binario del worker real
   - File descriptor del socket de comunicación con el cliente

2. **Ejecución del worker**: Usa `execv()` para reemplazar su proceso con el del binario del worker real

3. **Transmisión de información**: El worker real recibe el file descriptor del socket como argumento, permitiendo comunicación directa con el cliente

## Uso típico

```bash
./dummy_interpreter /ruta/al/worker_binario numero_fd_socket
```

## Beneficios

- **Flexibilidad**: Permite usar lenguajes compilados a binario como workers
- **Rendimiento**: Los workers binarios ofrecen mayor rendimiento que los interpretados
- **Seguridad**: Aísma la ejecución del worker manteniendo el control en RiverD
- **Portabilidad**: Funciona con cualquier binario que se comporte como un worker válido

## Integración con RiverD

Cuando se configura RiverD con:
- `binary_path = /ruta/a/dummy_interpreter`
- `worker_path = /ruta/a/worker_compilado.bin`

RiverD pasará el file descriptor del socket como argumento al dummy interpreter, que a su vez se lo pasará al worker binario real.