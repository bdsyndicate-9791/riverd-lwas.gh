<?php
// Worker simple para phpwkd
// Recibe como argumento el file descriptor del socket

$socket_fd = (int)$argv[1];
$socket = fopen("php://fd/$socket_fd", "r+");

// Leer la solicitud
$request = '';
while (!feof($socket)) {
    $chunk = fread($socket, 8192);
    if ($chunk === false) break;
    $request .= $chunk;
    if (strpos($request, "\r\n\r\n") !== false) break; // Cabeceras completas
}

// Enviar una respuesta HTTP válida
$response = "HTTP/1.1 200 OK\r\n";
$response .= "Content-Type: text/plain\r\n";
$response .= "Connection: close\r\n";
$response .= "Content-Length: 13\r\n";
$response .= "\r\n";
$response .= "Hello World!";

fwrite($socket, $response);
fclose($socket);
?>