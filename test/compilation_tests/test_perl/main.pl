#!/usr/bin/env perl

package main;
use strict;
use warnings;
use diagnostics;
use DfiiBridgeCore;
use threads;

print "Hello World!\n";

#
# Simple Logger Callback
#
{
  package SimpleLogger;
  use base 'DfiiBridgeCore::LoggingCallback';
  sub log {
    my ($self, $level, $msg) = @_;
    print "$level: $msg\n";
  }
}

{
  package PingPongCallback;
  use base 'DfiiBridgeCore::RemoteCallback';
  sub callback {
    my ($self, $ws, $call_ref) = @_;
    my $arg1 = DfiiBridgeCorec::Svector_get($call_ref, 0);

    my @pong = ('pong');
    return $arg1 . $ws->execute("echo", \@pong)->[0];
  }
}

{
  package EchoCallback;
  use base 'DfiiBridgeCore::RemoteCallback';

  sub callback {
    my ($self, $ws, $call_ref) = @_;
    my $arg1 = DfiiBridgeCorec::Svector_get($call_ref, 0);
    return $arg1;
  }
}

my $server_userdata = new DfiiBridgeCore::SSmap();
$server_userdata->set("key1", "value1");


my $target_server = new DfiiBridgeCore::DfiiBridgeServer($server_userdata);
my $origin_server = new DfiiBridgeCore::DfiiBridgeServer();
my $aClient = new DfiiBridgeCore::DfiiBridgeClient();

my $loggingCallback = SimpleLogger->new();
$loggingCallback->DISOWN();

$target_server->register_logging_function($loggingCallback);
$origin_server->register_logging_function($loggingCallback);
$aClient->register_logging_function($loggingCallback);

my $echoCallback = EchoCallback->new();
my $pingPongCallback = PingPongCallback->new();

$echoCallback->DISOWN();
$pingPongCallback->DISOWN();

$target_server->register_function("echo", $echoCallback);
$origin_server->register_function("echo", $echoCallback);
$target_server->register_function("ping_pong", $pingPongCallback);
$origin_server->register_function("ping_pong", $pingPongCallback);

my $t1 = threads->create(sub { $origin_server->listen(); });
my $t2 = threads->create(sub { $target_server->listen(); });

sleep(1);


$aClient->set_origin_session($origin_server->get_session());
$aClient->connect_to_endpoint($target_server->get_session());

my @cmd = ('hello world');
my $ret = $aClient->execute("echo", \@cmd);
print "Answer (expecting hello world): @$ret \n";


@cmd = ('ping');
$ret = $aClient->execute("ping_pong", \@cmd);
print "Answer (expecting pingpong): @$ret \n";