program worker_pascal_final;

{$mode objfpc}{$H+}

uses
  Classes, SysUtils, BaseUnix;

var
  SocketFD: Integer;
  RequestBuffer: array[0..8191] of Char;
  Response: AnsiString;
  BytesRead: LongInt;
  DateTimeStr: String;
  FullResponse: AnsiString;
  ResponseLength: LongInt;

begin
  // Verificar número de argumentos
  if ParamCount < 1 then begin
    WriteLn(StdErr, 'Usage: ', ExtractFileName(ParamStr(0)), ' <socket_fd>');
    Halt(1);
  end;

  // Convertir el argumento a número (file descriptor del socket)
  SocketFD := StrToIntDef(ParamStr(1), -1);
  if SocketFD < 3 then begin  // 0, 1, 2 son stdin, stdout, stderr
    WriteLn(StdErr, 'Error: File descriptor inválido: ', ParamStr(1));
    Halt(1);
  end;

  // Recibir la solicitud HTTP del cliente (solo para sincronización)
  BytesRead := fpread(SocketFD, @RequestBuffer, SizeOf(RequestBuffer) - 1);
  if BytesRead <= 0 then begin
    fpclose(SocketFD);
    Halt(0);
  end;

  // Asegurar que el buffer termina en null
  RequestBuffer[BytesRead] := #0;

  // Obtener fecha y hora actual
  DateTimeStr := FormatDateTime('yyyy-mm-dd hh:nn:ss', Now());

  // Crear la respuesta HTML completa
  Response := 
    '<!DOCTYPE html>'#10 +
    '<html lang="es">'#10 +
    '<head>'#10 +
    '  <meta charset="UTF-8">'#10 +
    '  <meta name="viewport" content="width=device-width, initial-scale=1.0">'#10 +
    '  <title>RiverD LWAS - Pascal Worker</title>'#10 +
    '  <style>'#10 +
    '    body { font-family: Arial, sans-serif; background: #f5f5f5; text-align: center; margin-top: 50px; }'#10 +
    '    .container { max-width: 600px; margin: 0 auto; background: white; padding: 30px; border-radius: 10px; box-shadow: 0 4px 6px rgba(0,0,0,0.1); }'#10 +
    '    h1 { color: #2c3e50; }'#10 +
    '    .subtitle { color: #7f8c8d; margin: 20px 0; }'#10 +
    '    .info-box { background: #ecf0f1; padding: 15px; margin: 20px 0; border-radius: 5px; text-align: left; }'#10 +
    '  </style>'#10 +
    '</head>'#10 +
    '<body>'#10 +
    '  <div class="container">'#10 +
    '    <h1> ///// Pascal Worker ///// </h1>'#10 +
    '    <p class="subtitle">Worker efímero en Pascal compilado a binario nativo</p>'#10 +
    '    <div class="info-box">'#10 +
    '      <p><strong>Tecnología:</strong> Free Pascal (FPC)</p>'#10 +
    '      <p><strong>Framework:</strong> RiverD LWAS</p>'#10 +
    '      <p><strong>Arquitectura:</strong> SocketPair + Binario Nativo</p>'#10 +
    '      <p><strong>Compilación:</strong> fpc -O3 -gl</p>'#10 +
    '    </div>'#10 +
    '    <p><em>Esto es computación real, no bytecode ni VMs</em></p>'#10 +
    '    <p><small>Powered by RiverD LWAS + Pascal Native Binary</small></p>'#10 +
    '    <p><small>Hora: ' + DateTimeStr + '</small></p>'#10 +
    '  </div>'#10 +
    '</body>'#10 +
    '</html>';

  // Calcular longitud de la respuesta
  ResponseLength := Length(Response);

  // Crear la respuesta HTTP completa
  FullResponse := 
    'HTTP/1.1 200 OK'#13#10 +
    'Content-Type: text/html; charset=UTF-8'#13#10 +
    'Content-Length: ' + IntToStr(ResponseLength) + #13#10 +
    'Connection: close'#13#10 +
    #13#10 +
    Response;

  // Enviar la respuesta completa al socket
  fpwrite(SocketFD, FullResponse[1], Length(FullResponse));

  // Cerrar el socket
  fpclose(SocketFD);

  // Terminar correctamente
  Halt(0);
end.