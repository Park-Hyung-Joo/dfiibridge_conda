package ChannelServerTests;

use boolean;
use Data::Compare;
use Sys::Hostname;

use DfiiBridgeCore;
use File::Tempdir;

use Test::More;
use Test::Exception;
use base qw(Test::Class);

my $dummySession = nil;
my $userHomePath = nil;


sub setup : Test(setup)
{
    $dummySession = new DfiiBridgeCore::Session("Dummy", 13, "noKey");
    $userHomePath = File::Tempdir->new();
    $ENV{'HOME'} = $userHomePath->name;
}

sub test_constructor : Test(4)
{
    $myServer = new DfiiBridgeCore::ChannelServer();
    ok(defined $myServer);

    is(DfiiBridgeCorec::ChannelServer_bind_address_get($myServer), "");
    is($myServer->get_hostname(), hostname);
    throws_ok{$myServer->get_port()} "/TypeError get_port: stoi/";
};


sub test_bind_free_port : Test(4)
{
    $myServer = new DfiiBridgeCore::ChannelServer();
    ok(defined $myServer);

    lives_ok{$myServer->bind_free_port()};
    like(DfiiBridgeCorec::ChannelServer_bind_address_get($myServer), qr/tcp:\/\//);
    cmp_ok($myServer->get_port(), '>', 1);
};

sub test_bind : Test(6)
{
    $myServer = new DfiiBridgeCore::ChannelServer();
    ok(defined $myServer);

    $invalid_addr = "Infineon";
    throws_ok{$myServer->bind($invalid_addr)} "/RuntimeError bind: Invalid argument/";
    is(DfiiBridgeCorec::ChannelServer_bind_address_get($myServer), "");

    $invalid_addr = "tcp://0.0.0.0:8911";
    lives_ok{$myServer->bind($invalid_addr)};
    is(DfiiBridgeCorec::ChannelServer_bind_address_get($myServer), $invalid_addr);
    is($myServer->get_port(), 8911);
};


Test::Class->runtests;
