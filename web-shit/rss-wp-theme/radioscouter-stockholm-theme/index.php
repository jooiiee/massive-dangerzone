<?php
/**
 * Inläggslistan (och reservmall för allt som saknar egen mall)
 *
 * @package RadioScouter
 */

get_header();

if ( is_home() && ! is_front_page() ) {
	$radioscouter_title = single_post_title( '', false );
} else {
	$radioscouter_title = radioscouter_option( 'blog_title' );
}
?>

<main id="primary" class="site-main container">
	<?php if ( $radioscouter_title ) : ?>
		<header class="page-header">
			<h1 class="page-title"><?php echo esc_html( $radioscouter_title ); ?></h1>
		</header>
	<?php endif; ?>

	<?php get_template_part( 'template-parts/post-list' ); ?>
</main>

<?php
get_footer();
