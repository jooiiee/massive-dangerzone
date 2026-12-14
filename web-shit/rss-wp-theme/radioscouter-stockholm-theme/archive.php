<?php
/**
 * Arkiv: kategorier, etiketter, författare och datum
 *
 * @package RadioScouter
 */

get_header();
?>

<main id="primary" class="site-main container">
	<header class="page-header">
		<?php the_archive_title( '<h1 class="page-title">', '</h1>' ); ?>
		<?php the_archive_description( '<div class="page-subtitle archive-description">', '</div>' ); ?>
	</header>

	<?php get_template_part( 'template-parts/post-list' ); ?>
</main>

<?php
get_footer();
